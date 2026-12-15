#include "../Source/Processor.h"
#include "../Source/Cat.h"
#include <juce_audio_formats/juce_audio_formats.h>
#include <iostream>
using namespace juce;
using namespace blackcat;
static void check(bool ok, String msg)
{
    if (!ok) throw std::runtime_error(msg.toStdString());
}
static void saveImage(File f, Image image)
{
    FileOutputStream stream(f);
    stream.setPosition(0);
    stream.truncate();
    check(PNGImageFormat().writeImageToStream(image,stream),"PNG");
}
static void manifest(Processor& p,File path)
{
    auto doc = JSON::parse(path);
    auto* params = doc["parameters"].getArray();
    check(doc["plugin"].toString() == p.getName() && doc["version"].toString() == JucePlugin_VersionString
          && params && params->size() == p.getParameters().size(),"Manifest");
    for (int i=0; i<params->size(); ++i)
    {
        auto item = params->getReference(i);
        auto* q = p.state.getParameter(item["id"].toString());
        check(q && p.getParameters()[i] == q && q->getName(64) == item["name"].toString(),"Name/ID");
        auto range = q->getNormalisableRange();
        auto close = [](float a, float b) { return std::abs(a-b)<.0001f; };
        check(close(q->convertFrom0to1(q->getDefaultValue()),(float)item["default"]),"Default");
        if (auto* choices = item["choices"].getArray())
        {
            check(q->getNumSteps() == choices->size(),"Choice count");
            for (int n=0; n<choices->size(); ++n)
                check(q->getText(q->convertTo0to1((float)n),64) == (*choices)[n].toString(),"Choice text");
        }
        else if (item["type"].toString()=="bool") check(q->isBoolean(),"Bool");
        else check(close(range.start,item["min"]) && close(range.end,item["max"]) &&
                   close(range.skew,item["skew"]) && close(range.interval,item["step"]) &&
                   q->getLabel() == item["unit"].toString(),"Range");
        for (float t : {0.f,.5f,1.f})
            if (q->getNumSteps() > 2 || t != .5f)
                check(close(q->convertTo0to1(q->convertFrom0to1(t)),t),"Round trip");
    }
}
static void mouthAnimation()
{
    auto render = [](float drive, float voice)
    {
        Image image(Image::RGB,120,100,true);
        Graphics g(image);
        g.addTransform(AffineTransform::translation(60,-15));
        art::cat(g,drive,0,voice,0);
        return image;
    };
    auto matches = [](const Image& a, const Image& b)
    {
        for (int y = 0; y < a.getHeight(); ++y)
            for (int x = 0; x < a.getWidth(); ++x)
                if (a.getPixelAt(x,y) != b.getPixelAt(x,y)) return false;
        return true;
    };
    for (float drive : {0.f,.12f,.25f,.26f})
    {
        const auto quiet = render(drive,0);
        for (float level : {.1f,.5f,1.f})
            check(matches(quiet,render(drive,level)),"Input moved the closed mouth or chin");
    }
    for (float drive : {.45f,1.f})
        check(!matches(render(drive,0),render(drive,1)),"Open mouth did not react to input");
}

static void previews(Processor& p, File out)
{
    Image strip(Image::RGB,1500,706,true);
    int index = 0;
    for (float v : {.0f,.25f,.45f,.7f,1.f,-1.f})
    {
        p.state.getParameter(ids[0])->setValueNotifyingHost(std::max(0.f,v));
        p.state.getParameter(ids[3])->setValueNotifyingHost(v<0 ? 1.f : 0.f);
        std::unique_ptr<AudioProcessorEditor> ui(p.createEditor());
        auto image = ui->createComponentSnapshot(ui->getLocalBounds());
        saveImage(out.getChildFile(v < 0 ? "bypass.png" : "cat-" + String(roundToInt(v*100)) + ".png"),image);
        if (v == 0 || v == .45f || v == 1) Graphics(strip).drawImageAt(image,index++*500,0);
        if (v == .45f)
        {
            auto* panel = ui->getChildComponent(0);
            int k=0;
            for (auto* ctrl : panel->getChildren())
                if (auto* dial = dynamic_cast<Slider*>(ctrl))
                {
                    const double before = dial->getValue();
                    dial->setValue(.831,sendNotificationSync);
                    check(std::abs(p.state.getParameter(ids[k++])->getValue()-.831f)<.001f,"Dial binding");
                    dial->setValue(before,sendNotificationSync);
                }
            check(k == 3,"Dial count");
            for (auto* ctrl : panel->getChildren())
                if (auto* button = dynamic_cast<Button*>(ctrl))
                {
                    auto* q = p.state.getParameter(button->getName() == "Bypass" ? "bypass" : "oversampling");
                    q->setValueNotifyingHost(1);
                    check(button->getToggleState(),"Switch on");
                    q->setValueNotifyingHost(0);
                    check(!button->getToggleState(),"Switch off");
                }
        }
    }
    check(strip.getPixelAt(60,60).getBrightness() > .1f,"Blank preview");
    saveImage(out.getChildFile("BlackCat.png"),strip);
}

constexpr int rate = 48000;
// Identical automation events split into different host buffer lengths.
static void partitions()
{
    auto render = [](int block)
    {
        Settings s{.4f,.3f,.5f,false,false};
        Drive fx;
        fx.prepare(rate,127,s);
        AudioBuffer<float> data(2,8192);
        Random noise(1983);
        for (int i=0; i<data.getNumSamples(); ++i)
            for (int c=0; c<2; ++c) data.setSample(c,i,noise.nextFloat()*.2f-.1f);
        for (int i=0; i<8192; i+=block)
        {
            s.highQuality = (i/1024)%2;
            s.drive = .15f + (i/1024)*.12f;
            s.bypass = (i/1024)==3;
            AudioBuffer<float> sub(data.getArrayOfWritePointers(),2,i,block);
            fx.process(sub,s);
        }
        return data;
    };
    auto a = render(32), b = render(1024);
    for (int c=0; c<2; ++c)
        for (int i=0; i<8192; ++i)
            check(std::abs(a.getSample(c,i) - b.getSample(c,i)) < .00002f,"Block-size dependent output");
}
static void demo(Processor& p,File f)
{
    // Short synthetic plucked-string riff. Repeat the exact same input for A/B.
    constexpr int beat = 12000, size = 12 * beat;
    AudioBuffer<float> riff(1,size);
    riff.clear();
    Random rnd(74);
    auto pluck = [&](int start,int note,int length,float gain,bool muted)
    {
        const int n = roundToInt(rate / MidiMessage::getMidiNoteInHertz(note) - .5);
        std::vector<float> ring(n);
        for (auto& v:ring) v = rnd.nextFloat()-.5f;
        float z=0;
        for (int i=0; i<length; ++i)
        {
            auto& s = ring[i%n];
            float current = s;
            s = (muted ? .91f : .993f)*.5f*(s + ring[(i+1)%n]);
            z += .24f*(current-z);
            float env = jmin(1.f,i/55.f,(length-i)/850.f);
            riff.addSample(0,start+i,z*gain*env);
        }
    };
    for (int i : {0,1,2,4,5,6,8})
    {
        int root = i == 2 ? 43 : i == 6 ? 45 : 40;
        bool muted = i%4 < 2;
        for (int s=0; s<3; ++s)
            pluck(i*beat+90*s,root+s*7-(s==2 ? 2 : 0),muted ? 9300 : i == 8 ? 42000 : 23000,.42f,muted);
    }
    AudioBuffer<float> result(1,size*4);
    int j = 0;
    for (float v : {-1.f,.12f,.45f,.94f})
    {
        AudioBuffer<float> audio(riff);
        if (v >= 0)
        {
            p.state.getParameter(ids[0])->setValueNotifyingHost(v);
            p.state.getParameter(ids[3])->setValueNotifyingHost(0);
            p.prepareToPlay(rate,257);
            MidiBuffer m;
            p.processBlock(audio,m);
        }
        auto rms = audio.getRMSLevel(0,0,size);
        std::cout << "Drive " << v << " RMS " << rms << std::endl;
        check(rms > .005f,"Demo silent");
        audio.applyGain(jmin(.85f / audio.getMagnitude(0,size),.105f / rms));
        result.copyFrom(0,j++*size,audio,0,0,size);
    }
    auto file = f.createOutputStream();
    check(file && file->setPosition(0) && file->truncate().wasOk(),"WAV file");
    std::unique_ptr<OutputStream> stream(std::move(file));
    auto writer = WavAudioFormat().createWriterFor(stream,AudioFormatWriterOptions()
                 .withSampleRate(rate).withNumChannels(1).withBitsPerSample(24));
    check(writer && writer->writeFromAudioSampleBuffer(result,0,result.getNumSamples()),"WAV");
}

int main(int argc,char** argv) try
{
    ScopedJuceInitialiser_GUI gui;
    check(argc == 2,"Pass BlackCat project directory");
    auto root = File::getCurrentWorkingDirectory().getChildFile(argv[1]);
    auto out = root.getChildFile("build/checks");
    check(out.createDirectory().wasOk(),"Output dir");
    Processor p;
    manifest(p,root.getChildFile("parameters.json"));
    partitions();
    mouthAnimation();
    previews(p,out);
    demo(p,out.getChildFile("BlackCat.wav"));
    MidiBuffer m;
    for (auto high : {false,true})
    {
        p.state.getParameter("oversampling")->setValueNotifyingHost(high ? 1.f : 0.f);
        p.state.getParameter("bypass")->setValueNotifyingHost(1);
        p.prepareToPlay(rate,31);
        AudioBuffer<float> b(2,2048);
        b.clear();
        b.setSample(0,0,.75f);
        p.processBlock(b,m);
        check(b.getSample(0,p.getLatencySamples()) == .75f && b.getMagnitude(1,0,2048)==0,"Bypass");
        p.state.getParameter("bypass")->setValueNotifyingHost(0);
        auto response = [&](float filter)
        {
            p.state.getParameter("filter")->setValueNotifyingHost(filter);
            p.reset();
            for (int i=0;i<2048;++i) b.setSample(0,i,.1f*std::sin(MathConstants<double>::twoPi*i/8));
            p.processBlock(b,m);
            return b.getRMSLevel(0,1024,1024);
        };
        check(response(0) > 5*response(1),"Reverse filter");
        p.state.getParameter("volume")->setValueNotifyingHost(0);
        p.processBlock(b,m);
        check(b.getMagnitude(0,1024,1024)==0,"Mute");
        p.state.getParameter("volume")->setValueNotifyingHost(.5f);
    }
    std::cout << "Manifest, GUI, audio, bypass, filter and mute OK" << std::endl;
    return 0;
}
catch (const std::exception& e) { std::cerr << e.what() << std::endl; return 1; }
