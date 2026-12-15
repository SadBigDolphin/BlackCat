#include "Processor.h"
#include "Cat.h"

namespace blackcat
{
using namespace juce;
using namespace art;
namespace
{
constexpr int width = 500, height = 706;
constexpr int centre(int i) { return 101 + i * 149; }
Font lettering(float size)
{
    return Font(FontOptions("Impact",size,Font::plain)).withExtraKerningFactor(.055f);
}

void label(Graphics& g, const String& s, int x, int y, int w, float h, Colour colour = ink)
{
    g.setColour(colour);
    g.setFont(lettering(h));
    g.drawText(s,x-w/2,y-17,w,34,Justification::centred);
}
void spark(Graphics& g, float x, float y, float r, Colour c)
{
    Path p;
    for (int i = 0; i < 8; ++i)
    {
        auto a = MathConstants<float>::pi * .25f * i;
        float scale = i%2 ? .29f : 1.f;
        Point<float> pt(x+std::cos(a)*r*scale,y+std::sin(a)*r*scale*1.3f);
        if (i) p.lineTo(pt);
        else p.startNewSubPath(pt);
    }
    p.closeSubPath();
    fill(g,p,c);
}
void wordmark(Graphics& g)
{
    // Fit and rotate each glyph separately for a slightly uneven printed arch.
    Path mark;
    constexpr float angles[]{-.15f,-.11f,-.09f,-.04f,.015f,.05f,.09f,.12f};
    for (int i=0; i<8; ++i)
    {
        GlyphArrangement glyph;
        glyph.addLineOfText(lettering(85),String::charToString("BLACKCAT"[i]),0,0);
        Path p;
        glyph.createPath(p);
        float x = 60 + 44.5f*i + (i>=5 ? 16.f : 0.f);
        float y = 426 + .00056f*(x-222)*(x-222);
        p.scaleToFit(-21,-33,42,66,false);
        p.applyTransform(AffineTransform::shear(-.095f,0).rotated(angles[i]).translated(x+21,y+33));
        mark.addPath(p);
    }
    auto shadow = mark;
    shadow.applyTransform(AffineTransform::translation(3,7));
    line(g,shadow,scarlet,12);
    fill(g,shadow,scarlet);
    line(g,mark,ink,11);
    fill(g,mark,cream);
    line(g,mark,ink,1.8f);

    fill(g,polygon({{93,521},{177,521},{177,558},{93,558},{106,539}}),ink);
    fill(g,polygon({{407,521},{323,521},{323,558},{407,558},{394,539}}),ink);
    g.setColour(gold);
    g.fillRect(133,511,234,40);
    g.setColour(ink);
    g.fillRect(137,512,226,35);
    label(g,"D I S T O R T I O N",250,529,220,22,cream);
    spark(g,117,539,6,cream);
    spark(g,383,539,6,cream);
}
void steel(Graphics& g, float r)
{
    ColourGradient metal(Colour(0xff635c54),-r*.8f,-r*.9f,Colour(0xff797065),r*.8f,r*.9f,false);
    metal.addColour(.22,Colour(0xfffaf2df));
    metal.addColour(.43,Colour(0xffa1988e));
    metal.addColour(.65,Colour(0xff625b54));
    metal.addColour(.84,Colour(0xffe6dcd0));
    g.setGradientFill(metal);
    g.fillEllipse(-r,-r,2*r,2*r);
}
Image background()
{
    Image panel(Image::RGB,width,height,true);
    Graphics g(panel);
    g.fillAll(ink);
    g.setColour(Colour(0xff9c5124));
    g.fillRoundedRectangle(2,1,width-4,height-3,24);
    g.setGradientFill(ColourGradient(Colour(0xffffcc58),100,10,Colour(0xffec9926),410,685,false));
    g.fillRoundedRectangle(4,2,width-8,height-11,21);
    g.setColour(cream.withAlpha(.62f));
    g.drawRoundedRectangle(6,4,width-12,height-16,19,2);
    g.setColour(ink);
    g.drawRoundedRectangle(15,14,width-30,height-36,14,2.5f);

    for (float x : {32.f,468.f})
    for (float y : {31.f,666.f})
    {
        Graphics::ScopedSaveState save(g);
        g.addTransform(AffineTransform::rotation((x+y)*.04f).translated(x,y));
        oval(g,ink,0,0,10,10);
        steel(g,8);
        g.setColour(ink);
        g.fillRoundedRectangle(-6,-1.5f,12,3,1);
    }
    for (int i=0; i<3; ++i)
    {
        float x = (float)centre(i);
        for (int j=0; j<=24; ++j)
        {
            float a = jmap((float)j,0.f,24.f,-2.45f,2.45f);
            auto radial = [=](float r) { return Point<float>(x+std::sin(a)*r,106-std::cos(a)*r); };
            g.setColour(ink);
            g.drawLine({radial(52),radial(j%3 ? 56.f : 61.f)},j%3 ? 1.8f : 3.4f);
        }
        oval(g,ink.withAlpha(.28f),x+3,112,47,47);
    }
    // A halftone halo sits behind the silhouette and stays still during changes.
    for (int y=-16; y<=16; ++y)
    for (int x=-31; x<=31; ++x)
    {
        float f = 1.f - (x*x/980.f + y*y/279.f);
        if (f > 0)
            oval(g,scarlet.withAlpha(.72f),250+x*7.f+(y%2)*3.5f,297+y*8.f,4*f,4*f);
    }
    for (float side : {-1.f,1.f})
    {
        Graphics::ScopedSaveState save(g);
        g.addTransform(AffineTransform::scale(side,1).translated(250,300));
        auto bolt = polygon({{158,-98},{212,-91},{173,-51},{202,-48},{133,2},{157,-39},{131,-40}});
        line(g,bolt,ink,6);
        fill(g,bolt,scarlet);
        line(g,bolt,cream,2);
        spark(g,116,-117,9,ink);
        spark(g,204,-13,8,cream);
        spark(g,158,100,12,ink);
        spark(g,181,80,6,cream);
        spark(g,48,-113,6,cream);
    }
    wordmark(g);
    label(g,"OVERSAMPLE",111,578,150,16);
    label(g,"EFFECT",389,578,130,16);
    for (int x : {111,389})
    {
        g.setColour(ink);
        g.drawHorizontalLine(647,x-35.f,x+35.f);
        spark(g,(float)x,647,4,ink);
    }
    label(g,"M E L A N C H O L Y   D O L P H I N",250,670,360,13);
    return panel;
}

Image flecks()
{
    Image texture(Image::ARGB,width,height,true);
    Random rnd(31337);
    Image::BitmapData b(texture,Image::BitmapData::writeOnly);
    for (int i=0; i<66000; ++i)
    {
        int x = 12+rnd.nextInt(width-24), y = 12+rnd.nextInt(height-30);
        auto c = (i%2 ? cream : ink).withAlpha(.025f+rnd.nextFloat()*(i%25 ? .085f : .3f));
        b.setPixelColour(x,y,c);
        if (!(i%25)) b.setPixelColour(x+1,y,c);
    }
    return texture;
}

class DialLook final : public LookAndFeel_V4
{
    void drawRotarySlider(Graphics& g,int x,int y,int w,int h,float t,float a,float b,Slider&) override
    {
        Graphics::ScopedSaveState save(g);
        g.addTransform(AffineTransform::translation(x+w*.5f,y+h*.5f));
        oval(g,Colour(0xff100e0d),0,0,47,47);
        g.setGradientFill(ColourGradient(Colour(0xff575046),-20,-43,ink,12,42,false));
        g.fillEllipse(-44,-44,88,88);
        for (int i=0; i<42; ++i)
        {
            float theta = MathConstants<float>::twoPi * i / 42;
            float dx = std::cos(theta), dy = std::sin(theta);
            g.setColour(Colour(0xff15130f));
            g.drawLine(dx*37,dy*37,dx*45,dy*45,2.8f);
        }
        oval(g,Colour(0xff12110e),0,0,38,38);
        g.setGradientFill(ColourGradient(Colour(0xff454036),-14,-35,Colour(0xff1b1916),16,32,false));
        g.fillEllipse(-35,-35,70,70);
        g.setColour(cream.withAlpha(.28f));
        g.drawEllipse(-34,-34,68,68,1);
        g.addTransform(AffineTransform::rotation(a+t*(b-a)));
        g.setColour(cream);
        g.fillRoundedRectangle(-3.5f,-43,7,29,2);
        g.setColour(scarlet);
        g.fillRoundedRectangle(-3.5f,-43,7,7,1);
    }
};

class Switch final : public Button
{
public:
    explicit Switch(bool isFoot) : Button(isFoot ? "Bypass" : "Oversampling"), foot(isFoot)
    {
        setClickingTogglesState(foot);
        setTriggeredOnMouseDown(!foot);
    }
    void clicked(const ModifierKeys& modifiers) override
    {
        if (!foot)
        {
            const bool selectEight = modifiers.isAnyMouseButtonDown()
                ? getMouseXYRelative().x >= getWidth()/2 : !getToggleState();
            setToggleState(selectEight,dontSendNotification);
        }
    }
    void paintButton(Graphics& g,bool hover,bool down) override
    {
        g.addTransform(AffineTransform::translation(getWidth()*.5f,getHeight()*.5f));
        if (foot)
        {
            oval(g,ink.withAlpha(.25f),3,5,44,44);
            oval(g,ink,0,0,44,44);
            steel(g,41);
            Path nut;
            nut.addPolygon({0,0},6,37,.28f);
            fill(g,nut,Colour(0xffafa598));
            line(g,nut,ink,2);
            oval(g,ink,0,0,29,29);
            g.addTransform(AffineTransform::translation(0,down ? 3.f : -2.f));
            steel(g,26);
            oval(g,Colour(0xff50473c),0,0,21,21);
            steel(g,19);
            g.setColour(cream.withAlpha(.46f));
            g.drawEllipse(-23,-23,46,46,1.5f);
        }
        else
        {
            g.setColour(ink);
            g.fillRoundedRectangle(-47,-17,94,34,17);
            bool eight = getToggleState();
            g.setColour(cream);
            g.fillRoundedRectangle(eight ? 0.f : -44.f,-14,44,28,14);
            label(g,"4x",-22,0,40,19,eight ? cream : ink);
            label(g,"8x",22,0,40,19,eight ? ink : cream);
        }
        if (hover || hasKeyboardFocus(true))
        {
            g.setColour(cream);
            if (foot) g.drawEllipse(-43,-43,86,86,2);
            else g.drawRoundedRectangle(-48,-18,96,36,18,2);
        }
    }
private:
    bool foot;
};

class Panel final : public Component, private Timer
{
    Processor& processor;
    DialLook look;
    Slider knobs[3];
    Switch foot{true}, quality{false};
    std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> bindings[3];
    std::unique_ptr<AudioProcessorValueTreeState::ButtonAttachment> bypass;
    std::unique_ptr<ParameterAttachment> oversample;
    Image paper = background(), speckle = flecks();
    float emotion = 0, sleep = 0, level = 0, blink = 0;
    int idleTicks = 0;
public:
    explicit Panel(Processor& p) : processor(p)
    {
        setSize(width,height);
        auto s = p.settings();
        emotion = s.drive;
        sleep = s.bypass ? 1.f : 0.f;
        for (int i=0; i<3; ++i)
        {
            auto& dial = knobs[i];
            dial.setName(names[i]);
            dial.setSliderStyle(Slider::RotaryHorizontalVerticalDrag);
            dial.setRotaryParameters(MathConstants<float>::twoPi-2.45f,MathConstants<float>::twoPi+2.45f,true);
            dial.setTextBoxStyle(Slider::NoTextBox,false,0,0);
            dial.setLookAndFeel(&look);
            dial.setBounds(centre(i)-50,56,100,100);
            addAndMakeVisible(dial);
            bindings[i] = std::make_unique<AudioProcessorValueTreeState::SliderAttachment>(p.state,ids[i],dial);
            dial.setDoubleClickReturnValue(true,initial[i]);
            dial.onValueChange = [this] { repaint(30,16,440,30); };
        }
        foot.setBounds(202,565,96,96);
        quality.setBounds(58,590,106,48);
        addAndMakeVisible(foot);
        addAndMakeVisible(quality);
        bypass = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment>(p.state,ids[3],foot);
        oversample = std::make_unique<ParameterAttachment>(*p.state.getParameter(ids[4]),[this](float x)
        {
            quality.setToggleState(x > .5f,dontSendNotification);
        });
        oversample->sendInitialUpdate();
        quality.onClick = [this] { oversample->setValueAsCompleteGesture(quality.getToggleState() ? 1.f : 0.f); };
        startTimerHz(30);
    }
    ~Panel() override
    {
        stopTimer();
        for (auto& k : knobs) k.setLookAndFeel(nullptr);
    }

    void timerCallback() override
    {
        auto s = processor.settings();
        const float next = jmin(1.f,processor.activity.exchange(0)*4.f);
        const float nextSleep = s.bypass ? 1.f : 0.f;
        idleTicks = s.bypass || next > .025f ? 0 : (idleTicks + 1) % 136;
        const float nextBlink = jmax(0.f,1.f-std::abs(idleTicks-132)*.33334f);
        if (s.drive != emotion || nextSleep != sleep || next != level || blink != nextBlink)
        {
            auto approach = [](float a,float b) { return std::abs(a-b)<.002f ? b : a+.42f*(b-a); };
            emotion = approach(emotion,s.drive);
            sleep = approach(sleep,nextSleep);
            level = approach(level,next);
            blink = nextBlink;
            repaint(26,166,448,256);
            repaint(350,586,78,57);
        }
        for (int i=0; i<3; ++i)
        {
            bool now = knobs[i].isMouseOverOrDragging();
            if (hovered[i] != now) { hovered[i]=now; repaint(30,16,440,30); }
        }
    }
    bool hovered[3]{};
    void paint(Graphics& g) override
    {
        g.drawImageAt(paper,0,0);
        for (int i=0; i<3; ++i)
        {
            auto text = hovered[i] ? String(knobs[i].getValue()*100,1)+"%" : String(names[i]).toUpperCase();
            label(g,text,centre(i),30,126,19);
        }
        {
            Graphics::ScopedSaveState save(g);
            g.addTransform(AffineTransform::translation(250,303));
            cat(g,emotion*(1-sleep),sleep,level*(1-sleep),blink);
        }
        g.drawImageAt(speckle,0,0);
        g.addTransform(AffineTransform::translation(389,614));
        if (sleep < 1)
        {
            g.setGradientFill(ColourGradient(Colours::orange.withAlpha(.85f*(1-sleep)),0,0,
                                            Colours::red.withAlpha(0.f),28,0,true));
            g.fillEllipse(-28,-28,56,56);
        }
        oval(g,ink,0,0,16,16);
        steel(g,14);
        oval(g,ink,0,0,12,12);
        oval(g,Colour(0xffff3216).interpolatedWith(Colour(0xff5d291c),sleep),0,0,10,10);
        oval(g,cream.withAlpha(.8f-.6f*sleep),-3,-4,4,3);
    }
};

class Editor final : public AudioProcessorEditor
{
    Panel panel;
public:
    explicit Editor(Processor& p) : AudioProcessorEditor(p),panel(p)
    {
        addAndMakeVisible(panel);
        setResizable(true,true);
        getConstrainer()->setFixedAspectRatio(double(width)/height);
        setResizeLimits(350,494,900,1271);
        setSize(width,height);
    }
    void resized() override
    {
        panel.setTransform(AffineTransform::scale(getWidth()/(float)width,getHeight()/(float)height));
    }
};
}
AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
}
