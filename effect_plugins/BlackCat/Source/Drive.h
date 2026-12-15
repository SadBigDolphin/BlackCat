#pragma once
#include <juce_dsp/juce_dsp.h>

namespace blackcat
{
struct Settings
{
    float drive, filter, volume;
    bool bypass, highQuality;
};

// All internal delays use the host sample rate. Zero length is a passthrough.
struct Alignment
{
    void prepare(int length)
    {
        samples.setSize(2, length);
        reset();
    }
    void reset() { samples.clear(); pos = 0; }
    void process(juce::dsp::AudioBlock<float> block)
    {
        const auto length = samples.getNumSamples();
        if (length == 0) return;
        for (size_t i = 0; i < block.getNumSamples(); ++i)
        {
            for (size_t c = 0; c < block.getNumChannels(); ++c)
                std::swap(block.getChannelPointer(c)[i], samples.getWritePointer((int)c)[pos]);
            if (++pos == length) pos = 0;
        }
    }
    juce::AudioBuffer<float> samples;
    int pos = 0;
};

struct Pole
{
    float z = 0;
    float low(float x, float k) { return z += k * (x - z); }
    float high(float x, float k) { return x - low(x, k); }
    static float coefficient(float hz, float rate)
    {
        return -std::expm1(-juce::MathConstants<float>::twoPi * hz / rate);
    }
};

class Clipper
{
    using OS = juce::dsp::Oversampling<float>;
    OS os;
    int ratio;
    float slew = 0, bandwidth = 0;
    float op[2]{};
    Alignment alignment;
public:
    juce::AudioBuffer<float> output;
    explicit Clipper(int power)
        : os(2, power, OS::filterHalfBandFIREquiripple, true, true), ratio(1 << power) {}
    int prepare(float rate, int block)
    {
        output.setSize(2, block);
        os.initProcessing(block);
        slew = 155000.f / (rate * ratio);
        bandwidth = Pole::coefficient(18500.f, rate * ratio);
        return juce::roundToInt(os.getLatencyInSamples());
    }
    void pad(int n) { alignment.prepare(n); }
    void reset()
    {
        op[0] = op[1] = 0;
        os.reset();
        alignment.reset();
    }

    void render(juce::dsp::AudioBlock<float> input, const float* drives)
    {
        auto up = os.processSamplesUp(input);
        for (size_t c = 0; c < input.getNumChannels(); ++c)
        {
            auto* x = up.getChannelPointer(c);
            float v = op[c];
            for (size_t i = 0; i < input.getNumSamples(); ++i)
            {
                const float d = drives[i];
                const float hot = juce::jlimit(0.f, 1.f, (d - .52f) * 2.4f);
                const float bite = hot * hot * (3 - 2 * hot);
                const float limit = slew * (1 - .48f * d);
                const float k = bandwidth * (1 - .42f * d);
                for (int j = 0; j < ratio; ++j, ++x)
                {
                    // Bandwidth, slew and rail limits precede the diode knee.
                    v += juce::jlimit(-limit, limit, (*x - v) * k);
                    v = juce::jlimit(-3.8f, 3.8f, v);
                    const float threshold = v < 0 ? .63f - .15f * bite : .63f;
                    const float over = std::max(0.f, std::abs(v) - threshold);
                    const float knee = v - std::copysign(over * over / (.105f + over), v);
                    const float y = knee * (1 + bite * 2.6f);
                    const float saturated = y / std::sqrt(.46f + y * y);
                    *x = knee + bite * (.78f * saturated - knee);
                }
            }
            op[c] = v;
        }
        auto result = juce::dsp::AudioBlock<float>(output).getSubsetChannelBlock(0,input.getNumChannels())
                                                          .getSubBlock(0,input.getNumSamples());
        os.processSamplesDown(result);
        alignment.process(result);
    }
};

class Drive
{
    using Block = juce::dsp::AudioBlock<float>;
    struct Channel { Pole coupling, bass, presence, tone, dc; } ch[2];
    juce::SmoothedValue<float> drive, tone, volume, wet, quality;
    juce::AudioBuffer<float> input, curves;
    Clipper normal{2}, high{3};
    Alignment dry;
    int capacity = 0, latency = 0, warmup = 0;
    float rate = 48000, coupling = 0, bass = 0, presence = 0, dc = 0;

    float toneCoefficient(float filter) const
    {
        return Pole::coefficient(14500.f * std::pow(480.f / 14500.f, filter), rate);
    }

public:
    int prepare(float sr, int blockSize, Settings settings)
    {
        capacity = std::max(64, blockSize);
        rate = sr;
        input.setSize(2, capacity);
        curves.setSize(1, capacity);
        int a = normal.prepare(sr, capacity), b = high.prepare(sr, capacity);
        latency = std::max(a,b);
        normal.pad(latency - a);
        high.pad(latency - b);
        dry.prepare(latency);
        coupling = Pole::coefficient(32, rate);
        bass = Pole::coefficient(245, rate);
        presence = Pole::coefficient(1550, rate);
        dc = Pole::coefficient(18, rate);
        drive.reset(rate, .016);
        tone.reset(rate, .012);
        volume.reset(rate, .012);
        wet.reset(rate, .006);
        quality.reset(rate, .010);
        reset(settings);
        return latency;
    }
    void reset(Settings s)
    {
        for (auto& c : ch) c = {};
        normal.reset();
        high.reset();
        dry.reset();
        warmup = 0;
        drive.setCurrentAndTargetValue(s.drive);
        tone.setCurrentAndTargetValue(toneCoefficient(s.filter));
        volume.setCurrentAndTargetValue(s.volume);
        wet.setCurrentAndTargetValue(s.bypass ? 0.f : 1.f);
        quality.setCurrentAndTargetValue(s.highQuality ? 1.f : 0.f);
    }
    void process(juce::AudioBuffer<float>& buffer, Settings s)
    {
        if (!capacity || !buffer.getNumChannels()) return;
        drive.setTargetValue(s.drive);
        tone.setTargetValue(toneCoefficient(s.filter));
        volume.setTargetValue(s.volume);
        wet.setTargetValue(s.bypass ? 0.f : 1.f);
        const float q = s.highQuality ? 1.f : 0.f;
        if (q != quality.getTargetValue())
        {
            // Prime a dormant FIR path before crossfading. Both paths are
            // aligned, so switching never changes the reported host latency.
            if (!quality.isSmoothing())
            {
                (s.highQuality ? high : normal).reset();
                warmup = 2 * latency + 32;
            }
            quality.setTargetValue(q);
        }
        for (int i = 0; i < buffer.getNumSamples(); i += capacity)
            processChunk(Block(buffer).getSubBlock(i, std::min(capacity, buffer.getNumSamples() - i)));
    }
private:
    void processChunk(Block audio)
    {
        const auto n = audio.getNumSamples(), channels = audio.getNumChannels();
        auto* d = curves.getWritePointer(0);
        for (size_t i = 0; i < n; ++i)
        {
            d[i] = drive.getNextValue();
            const float g = 1.8f + d[i] * (5.f + d[i] * (32.f + 156.f * d[i]));
            for (size_t c = 0; c < channels; ++c)
            {
                auto& f = ch[c];
                const float x = f.coupling.high(audio.getChannelPointer(c)[i], coupling);
                const float body = f.bass.high(x,bass);
                const float edge = f.presence.high(x,presence);
                input.getWritePointer((int)c)[i] = 1.45f * x + g * (
                    (.46f - .36f * d[i]) * x + .7f * body + (.3f + .7f * d[i]) * edge);
            }
        }

        auto pre = Block(input).getSubsetChannelBlock(0,channels).getSubBlock(0,n);
        const bool useNormal = quality.getCurrentValue() < 1 || quality.isSmoothing();
        const bool useHigh = quality.getCurrentValue() > 0 || quality.isSmoothing();
        if (useNormal) normal.render(pre,d);
        if (useHigh) high.render(pre,d);
        dry.process(audio);
        for (size_t i = 0; i < n; ++i)
        {
            float mix = quality.getCurrentValue();
            if (warmup > 0) --warmup;
            else mix = quality.getNextValue();
            const float k = tone.getNextValue(), vol = volume.getNextValue();
            const float gain = vol * vol * (1.74f - .64f * d[i]);
            const float amount = wet.getNextValue();
            for (size_t c = 0; c < channels; ++c)
            {
                float y = useNormal ? (1-mix) * normal.output.getReadPointer((int)c)[i] : 0.f;
                if (useHigh) y += mix * high.output.getReadPointer((int)c)[i];
                y = ch[c].dc.high(ch[c].tone.low(y, k), dc) * gain;
                auto& x = audio.getChannelPointer(c)[i];
                x = (1-amount) * x + amount * y;
            }
        }
    }
};
}
