#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace blackcat::art
{
using namespace juce;
inline const Colour ink(0xff211d19), cream(0xffffecc1), scarlet(0xffce3925), gold(0xfff5b735);

inline void fill(Graphics& g, const Path& p, Colour c)
{
    g.setColour(c);
    g.fillPath(p);
}
inline void line(Graphics& g, const Path& p, Colour c, float w)
{
    g.setColour(c);
    g.strokePath(p,PathStrokeType(w,PathStrokeType::curved,PathStrokeType::rounded));
}
inline Path polygon(std::initializer_list<Point<float>> points)
{
    Path p;
    p.startNewSubPath(*points.begin());
    for (auto it = points.begin()+1; it != points.end(); ++it) p.lineTo(*it);
    p.closeSubPath();
    return p;
}
inline void oval(Graphics& g, Colour c, float x, float y, float rx, float ry)
{
    g.setColour(c);
    g.fillEllipse(x-rx,y-ry,2*rx,2*ry);
}
inline float ramp(float v, float a, float b)
{
    float t = jlimit(0.f,1.f,(v-a)/(b-a));
    return t*t*(3-2*t);
}

// The right half is reflected for the other side. The ear tips rotate
// outwards while the cheek contour grows progressively sharper tufts.
inline void cat(Graphics& g, float d, float sleep, float voice, float blink)
{
    const float fury = ramp(d,.37f,1), fur = ramp(d,.46f,1);
    const float ear = 103 + 29*fury, top = -122 + 57*fury;
    const float jaw = ramp(d,.26f,1) * (1-sleep);
    // Only the expression opens the mouth. Fade in audio motion with it.
    const float reveal = ramp(jaw,0,.12f);
    const float motion = voice * reveal;
    const float chin = 91 + 14*jaw + motion*4;
    const float eye = ramp(d,0,.31f) * (1-sleep) * (1-blink);
    Path head;
    head.startNewSubPath(0,-80);
    head.lineTo(24,-79-14*fur);
    head.lineTo(26,-78);
    head.lineTo(41,-76-29*fur);
    head.lineTo(43,-75);
    head.lineTo(44+25*fur,-75-25*fur);
    head.lineTo(44+17*fur,-75);
    head.cubicTo(72,-107+43*fury,ear-6,top-7,ear,top);
    head.quadraticTo(ear+8,top+14,105,-24);
    head.quadraticTo(115,-13,118+14*fur,-20*fur);
    head.lineTo(118,-1);
    head.lineTo(120+26*fur,16-18*fur);
    head.lineTo(117,16);
    head.lineTo(116+27*fur,35-6*fur);
    head.lineTo(111,32);
    head.lineTo(103+20*fur,53+7*fur);
    head.lineTo(97,51);
    head.quadraticTo(76,78,55,chin-9);
    head.quadraticTo(32,chin+1,0,chin);
    head.closeSubPath();
    Path both;
    both.addPath(head);
    both.addPath(head,AffineTransform::scale(-1.f,1.f));
    line(g,both,cream,10);
    fill(g,both,ink);
    line(g,both,ink,2);
    // A little unruly forelock breaks the symmetry.
    auto tuft = polygon({{-34,-68},{-42,-87-9*fur},{-14,-78},{-21,-94-7*fur},
                         {8,-83},{23,-94-12*fur},{20,-72},{35,-65}});
    line(g,tuft,cream,6);
    fill(g,tuft,ink);
    oval(g,ink,0,-65,46,15);
    for (float side : {-1.f,1.f})
    {
        Graphics::ScopedSaveState save(g);
        g.addTransform(AffineTransform::scale(side,1));
        Path inside;
        inside.startNewSubPath(58,-69);
        inside.quadraticTo(ear-26,top+25,ear-10,top+14);
        inside.quadraticTo(ear-7,top+27,97,-34);
        inside.quadraticTo(84,-54,58,-69);
        fill(g,inside,scarlet);
        fill(g,polygon({{59,-65},{76,-72+12*fury},{73,-63},{90,-63+16*fury},{83,-50},{98,-42},{81,-23}}),ink);
        // Off-white, ink-trapped eye shapes and notched pie-cut pupils.
        const float tilt = 29*fury*(1-blink);
        Path socket;
        const float corner = -5-5*eye+tilt*.6f;
        socket.startNewSubPath(11,corner);
        socket.cubicTo(25,4-66*eye+tilt*1.7f,60,5-80*eye+tilt,83,-10-16*eye-tilt*.55f);
        socket.cubicTo(65+29*eye,14+16*eye,28+6*eye,15+27*eye,11,corner);
        fill(g,socket,cream);
        if (eye > 0)
        {
            Graphics::ScopedSaveState clip(g);
            g.reduceClipRegion(socket);
            const float px = 36+9*fury, py = -9+10*fury;
            const float rx = 19-11*fury;
            oval(g,ink.withAlpha(ramp(eye,0,.45f)),px,py,rx,30);
            fill(g,polygon({{px,py-4},{px+rx+2,py-20},{px+rx+3,py-5}}),cream);
            oval(g,cream,px-5,py-12,3.6f,4.8f);
        }
        Path brow;
        brow.startNewSubPath(16,-53+27*fury);
        brow.quadraticTo(36,-71+13*fury,59,-60);
        brow.quadraticTo(40,-63+15*fury,16,-53+27*fury);
        fill(g,brow,cream);
        for (int i = 0; i < 3; ++i)
        {
            float y = 15 + i*13.f;
            Path whisker;
            whisker.startNewSubPath(76,y);
            whisker.quadraticTo(124,y+(i-1)*17.f,172-8.f*i,y+(i-1)*(28+fur*18)+10-14*d);
            whisker.quadraticTo(122,y+5+(i-1)*17.f,76,y+5);
            line(g,whisker,cream,3);
            fill(g,whisker,ink);
            oval(g,cream,60+6*(i%2),28+6.f*i,2,2);
        }
        fill(g,polygon({{82,53},{64,74},{34,82},{62,69}}),cream);
    }
    Path nose;
    nose.startNewSubPath(-14,15);
    nose.cubicTo(-14,9,14,9,14,15);
    nose.quadraticTo(11,22,0,26);
    nose.quadraticTo(-11,22,-14,15);
    fill(g,nose,cream);
    oval(g,ink,4,16,5,1.8f);

    const float corner = 30+8*fury, wide = 38+16*jaw;
    const float open = 44+44*jaw+motion*7;
    Path mouth;
    mouth.startNewSubPath(-wide,corner);
    mouth.quadraticTo(-17,46-14*jaw,0,31);
    mouth.quadraticTo(17,46-14*jaw,wide,corner);
    mouth.cubicTo(wide-7,open,19,open,0,open);
    mouth.cubicTo(-19,open,7-wide,open,-wide,corner);
    mouth.closeSubPath();
    if (reveal > 0)
    {
        Graphics::ScopedSaveState fade(g);
        if (reveal < 1) g.beginTransparencyLayer(reveal);
        fill(g,mouth,Colour(0xff491e1a));
        line(g,mouth,cream,3.5f);
        {
            Graphics::ScopedSaveState clip(g);
            g.reduceClipRegion(mouth);
            oval(g,scarlet,-8,open+3,21,7+12*jaw);
            oval(g,scarlet,10,open+4,19,6+12*jaw);
            for (float side : {-1.f,1.f})
            {
                Graphics::ScopedSaveState save(g);
                g.addTransform(AffineTransform::scale(side,1));
                fill(g,polygon({{wide-24,26},{wide-19,45+19*jaw},{wide-4,30}}),cream);
                fill(g,polygon({{13,open+4},{26,open-15*jaw},{31,open+1}}),cream);
                fill(g,polygon({{0,30},{10,43},{18,29}}),cream);
            }
        }
        if (reveal < 1) g.endTransparencyLayer();
    }
    if (reveal < 1)
    {
        Path smile;
        smile.startNewSubPath(-wide,corner);
        smile.quadraticTo(-20,51,0,31);
        smile.quadraticTo(20,51,wide,corner);
        line(g,smile,cream.withAlpha(1-reveal),4.5f);
    }
}
}
