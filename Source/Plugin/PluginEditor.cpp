#include "PluginEditor.h"
#include <cmath>
#include <functional>
#include <vector>

using namespace juce;
using namespace p5;

namespace
{
constexpr int   kCanvasW = 1960;
constexpr int   kCanvasH = 860;
constexpr float kPanelX = 24.0f, kPanelY = 16.0f, kPanelW = 1912.0f, kPanelH = 452.0f;

const Colour cSilk    (0xffedeae2);
const Colour cSilkDim (0xffb9b7b0);

inline float clampf (float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

Font silkFont (float size, bool bold = true)
{
    return Font (FontOptions ("Arial", size, bold ? Font::bold : Font::plain));
}

Colour panelBase (float y)
{
    const float t = clampf ((y - kPanelY) / kPanelH, 0.0f, 1.0f);
    const int r = (int) std::lround (52.0f + (41.0f - 52.0f) * t);
    const int g = (int) std::lround (56.0f + (45.0f - 56.0f) * t);
    const int b = (int) std::lround (61.0f + (49.0f - 61.0f) * t);
    return Colour::fromRGB (r, g, b);
}

void drawCentered (Graphics& g, const String& s, float cx, float cy, float size, Colour c, bool bold = true)
{
    g.setFont (silkFont (size, bold));
    g.setColour (c);
    g.drawText (s, Rectangle<float> (cx - 130.0f, cy - size * 0.72f, 260.0f, size * 1.44f),
                Justification::centred, false);
}

void drawWaveIcon (Graphics& g, int kind, Rectangle<float> a, Colour c, float thick)
{
    Path p;
    const float x = a.getX(), y = a.getY(), w = a.getWidth(), h = a.getHeight();
    if (kind == 0) // saw
    {
        p.startNewSubPath (x, y + h);
        p.lineTo (x + w - 1.5f, y);
        p.lineTo (x + w - 1.5f, y + h);
    }
    else if (kind == 1) // triangle
    {
        p.startNewSubPath (x, y + h);
        p.lineTo (x + w * 0.5f, y);
        p.lineTo (x + w, y + h);
        p.lineTo (x, y + h);
    }
    else // pulse
    {
        p.startNewSubPath (x, y + h);
        p.lineTo (x, y + 1.0f);
        p.lineTo (x + w * 0.5f, y + 1.0f);
        p.lineTo (x + w * 0.5f, y + h);
        p.lineTo (x + w, y + h);
    }
    g.setColour (c);
    g.strokePath (p, PathStrokeType (thick, PathStrokeType::mitered, PathStrokeType::butt));
}

void paintWood (Graphics& g, Rectangle<float> r, uint32_t seed, bool vertical = false)
{
    Graphics::ScopedSaveState ss (g);
    Path clip;
    clip.addRoundedRectangle (r, 14.0f);
    g.reduceClipRegion (clip);

    g.setGradientFill (ColourGradient (Colour (0xff805a39), r.getX(), r.getY(),
                                       Colour (0xff4a2e1c), r.getX(), r.getBottom(), false));
    g.fillRect (r);

    Random rng ((int64) seed);
    for (int i = 0; i < 190; ++i)
    {
        const float pos = (vertical ? r.getX() : r.getY()) + rng.nextFloat() * (vertical ? r.getWidth() : r.getHeight());
        const float amp = 1.5f + rng.nextFloat() * 7.0f;
        const float wl = 130.0f + rng.nextFloat() * 540.0f;
        const float ph = rng.nextFloat() * 6.283f;
        const bool light = rng.nextFloat() > 0.55f;
        const float a = light ? (0.035f + rng.nextFloat() * 0.09f) : (0.07f + rng.nextFloat() * 0.15f);
        const float th = 0.7f + rng.nextFloat() * 2.3f;

        Path p;
        const float from = vertical ? r.getY() - 10.0f : r.getX() - 10.0f;
        const float to   = vertical ? r.getBottom() + 10.0f : r.getRight() + 10.0f;
        for (float t = from; t <= to; t += 16.0f)
        {
            const float off = std::sin (t / wl * 6.283f + ph) * amp
                            + std::sin (t / (wl * 0.37f) + ph * 1.7f) * amp * 0.35f;
            const float xx = vertical ? pos + off : t;
            const float yy = vertical ? t : pos + off;
            if (t == from) p.startNewSubPath (xx, yy); else p.lineTo (xx, yy);
        }
        g.setColour ((light ? Colour (0xffc2925e) : Colour (0xff2a180d)).withAlpha (a));
        g.strokePath (p, PathStrokeType (th));
    }

    for (int i = 0; i < 1800; ++i)
    {
        const float x = r.getX() + rng.nextFloat() * r.getWidth();
        const float y = r.getY() + rng.nextFloat() * r.getHeight();
        g.setColour (Colour (0xff1c100a).withAlpha (0.04f + rng.nextFloat() * 0.07f));
        if (vertical) g.fillRect (x, y, 0.7f + rng.nextFloat() * 0.8f, 3.0f + rng.nextFloat() * 14.0f);
        else           g.fillRect (x, y, 3.0f + rng.nextFloat() * 14.0f, 0.7f + rng.nextFloat() * 0.8f);
    }

    g.setGradientFill (ColourGradient (Colour (0x26ffe2bd), r.getX(), r.getY(),
                                       Colour (0x00000000), r.getX(), r.getY() + r.getHeight() * 0.45f, false));
    g.fillRect (r.withHeight (r.getHeight() * 0.45f));
    g.setGradientFill (ColourGradient (Colour (0x00000000), r.getX(), r.getBottom() - r.getHeight() * 0.4f,
                                       Colour (0x5a000000), r.getX(), r.getBottom(), false));
    g.fillRect (r.withTop (r.getBottom() - r.getHeight() * 0.4f));

    g.setColour (Colour (0x880d0804));
    g.drawRoundedRectangle (r.reduced (1.0f), 14.0f, 2.0f);
    g.setColour (Colour (0x22ffe7c4));
    g.drawRoundedRectangle (r.reduced (3.0f), 12.0f, 1.0f);
}

void drawGroupFrame (Graphics& g, float x, float y, float w, float h, const String& title)
{
    g.setColour (cSilk.withAlpha (0.94f));
    g.drawRoundedRectangle (x, y, w, h, 14.0f, 2.2f);
    const Font f = silkFont (11.2f, true);
    const float tw = f.getStringWidthFloat (title);
    const float cx = x + w * 0.5f;
    g.setColour (panelBase (y));
    g.fillRect (cx - tw * 0.5f - 9.0f, y - 8.5f, tw + 18.0f, 17.0f);
    drawCentered (g, title, cx, y, 11.2f, cSilk);
}

void drawLineCaption (Graphics& g, float x1, float x2, float y, const String& cap, float fs = 8.2f)
{
    const float tw = silkFont (fs, true).getStringWidthFloat (cap) + 12.0f;
    const float cx = (x1 + x2) * 0.5f;
    g.setColour (cSilk.withAlpha (0.9f));
    g.drawLine (x1, y, cx - tw * 0.5f, y, 1.25f);
    g.drawLine (cx + tw * 0.5f, y, x2, y, 1.25f);
    drawCentered (g, cap, cx, y, fs, cSilk);
}

//==============================================================================
// Knob (custom drawn, drag / wheel / double click reset). Optionally blends two params.
//==============================================================================
class P5Knob : public Component, public SettableTooltipClient
{
public:
    P5Knob (Prophet5Processor& processor, const char* paramId, float radius, const char* blendParamId = nullptr)
        : proc (processor), r (radius)
    {
        par = proc.apvts.getParameter (paramId);
        if (blendParamId != nullptr) par2 = proc.apvts.getParameter (blendParamId);
        if (par != nullptr)
            setTooltip (par->getName (64) + (par2 != nullptr ? " (LFO <-> NOISE balance)" : ""));
        setMouseCursor (MouseCursor::UpDownResizeCursor);
    }

    int side() const { return (int) std::ceil (2.0f * (r + 21.0f)); }

    void paint (Graphics& g) override
    {
        if (par == nullptr) return;
        const float cx = getWidth() * 0.5f, cy = getHeight() * 0.5f;
        const float n = norm();

        // printed 0..10 scale
        for (int i = 0; i <= 10; ++i)
        {
            const float a = degreesToRadians (-135.0f + 27.0f * (float) i);
            const float px = std::sin (a), py = -std::cos (a);
            const float r0 = r + (i % 5 == 0 ? 4.6f : 5.4f);
            const float r1 = r + (i % 5 == 0 ? 9.6f : 8.4f);
            g.setColour (Colour (0xffe7e4dc).withAlpha (i % 5 == 0 ? 0.92f : 0.72f));
            g.drawLine (cx + px * r0, cy + py * r0, cx + px * r1, cy + py * r1, i % 5 == 0 ? 1.35f : 1.0f);
            const float nr = r + 14.2f;
            g.setFont (silkFont (5.8f, true));
            g.setColour (Colour (0xffdfdcd4).withAlpha (0.86f));
            g.drawText (String (i), Rectangle<float> (cx + px * nr - 6.0f, cy + py * nr - 4.0f, 12.0f, 8.0f),
                        Justification::centred, false);
        }

        // shadow
        g.setColour (Colour (0x88000000));
        g.fillEllipse (cx - r * 1.02f + 1.8f, cy - r * 1.02f + 3.0f, r * 2.04f, r * 2.04f);

        // black skirt
        g.setGradientFill (ColourGradient (Colour (0xff3a3d41), cx - r * 0.55f, cy - r * 0.65f,
                                           Colour (0xff090a0c), cx + r * 0.55f, cy + r * 0.75f, true));
        g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour (Colour (0xff505458));
        g.drawEllipse (cx - r + 0.6f, cy - r + 0.6f, r * 2.0f - 1.2f, r * 2.0f - 1.2f, 1.0f);
        // knurl marks on skirt
        for (int i = 0; i < 28; ++i)
        {
            const float a = (float) i * MathConstants<float>::twoPi / 28.0f;
            const float px = std::cos (a), py = std::sin (a);
            g.setColour (i % 2 == 0 ? Colour (0x18ffffff) : Colour (0x22000000));
            g.drawLine (cx + px * r * 0.80f, cy + py * r * 0.80f,
                        cx + px * r * 0.97f, cy + py * r * 0.97f, 0.9f);
        }

        // chamfer ring
        g.setColour (Colour (0xff050607));
        g.fillEllipse (cx - r * 0.72f, cy - r * 0.72f, r * 1.44f, r * 1.44f);

        // brushed silver cap
        const float cr = r * 0.64f;
        g.setGradientFill (ColourGradient (Colour (0xfff4f3ec), cx - cr * 0.55f, cy - cr * 0.62f,
                                           Colour (0xff8d9194), cx + cr * 0.60f, cy + cr * 0.70f, false));
        g.fillEllipse (cx - cr, cy - cr, cr * 2.0f, cr * 2.0f);
        for (int i = 0; i < 16; ++i)
        {
            const float a = -MathConstants<float>::pi + (float) i * MathConstants<float>::twoPi / 16.0f;
            const float sx = std::cos (a), sy = std::sin (a);
            g.setColour (i % 2 == 0 ? Colour (0x16ffffff) : Colour (0x16000000));
            g.drawLine (cx + sx * cr * 0.32f, cy + sy * cr * 0.32f,
                        cx + sx * cr * 0.95f, cy + sy * cr * 0.95f, 0.7f);
        }
        g.setGradientFill (ColourGradient (Colour (0x70fffdf6), cx - cr * 0.5f, cy - cr * 0.55f,
                                           Colour (0x00fffdf6), cx + cr * 0.12f, cy + cr * 0.16f, true));
        g.fillEllipse (cx - cr, cy - cr, cr * 2.0f, cr * 2.0f);
        g.setGradientFill (ColourGradient (Colour (0x00000000), cx - cr * 0.05f, cy - cr * 0.05f,
                                           Colour (0x4a070708), cx + cr * 0.78f, cy + cr * 0.82f, true));
        g.fillEllipse (cx - cr, cy - cr, cr * 2.0f, cr * 2.0f);
        g.setColour (Colour (0xff4c5155));
        g.drawEllipse (cx - cr, cy - cr, cr * 2.0f, cr * 2.0f, 1.15f);
        // top arc glint
        {
            Path arc;
            arc.addCentredArc (cx, cy, cr - 2.0f, cr - 2.0f, 0.0f,
                               degreesToRadians (-148.0f), degreesToRadians (-52.0f), true);
            g.setColour (Colour (0xbbffffff));
            g.strokePath (arc, PathStrokeType (1.0f));
        }
        // centre boss
        g.setColour (Colour (0x55000000));
        g.fillEllipse (cx - cr * 0.15f + 0.5f, cy - cr * 0.15f + 0.8f, cr * 0.32f, cr * 0.32f);
        g.setColour (Colour (0xccd9dbda));
        g.fillEllipse (cx - cr * 0.13f, cy - cr * 0.13f, cr * 0.26f, cr * 0.26f);

        // black pointer
        const float a = degreesToRadians (-135.0f + 270.0f * n);
        const float px = std::sin (a), py = -std::cos (a);
        const float lw = jmax (2.0f, r * 0.105f);
        g.setColour (Colour (0x66000000));
        g.drawLine (cx - px * r * 0.16f + 1.0f, cy - py * r * 0.16f + 1.2f,
                    cx + px * r * 0.90f + 1.0f, cy + py * r * 0.90f + 1.2f, lw);
        g.setColour (Colour (0xff111214));
        g.drawLine (cx - px * r * 0.16f, cy - py * r * 0.16f,
                    cx + px * r * 0.90f, cy + py * r * 0.90f, lw);
        g.setColour (Colour (0x44ffffff));
        g.drawLine (cx + px * r * 0.30f - 0.7f, cy + py * r * 0.30f - 0.7f,
                    cx + px * r * 0.86f - 0.7f, cy + py * r * 0.86f - 0.7f, 0.7f);
    }

    void mouseDown (const MouseEvent& e) override
    {
        dragging = true;
        dragStartNorm = norm();
        accum = 0.0f;
        lastY = e.position.y;
        beginG();
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (! dragging) return;
        const float dy = e.position.y - lastY;
        lastY = e.position.y;
        const float fine = e.mods.isShiftDown() ? 0.22f : 1.0f;
        accum -= dy * (1.0f / 165.0f) * fine;
        applyG (jlimit (0.0f, 1.0f, dragStartNorm + accum));
        repaint();
    }
    void mouseUp (const MouseEvent&) override
    {
        if (dragging) { endG(); dragging = false; }
    }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override
    {
        beginG();
        applyG (jlimit (0.0f, 1.0f, norm() + w.deltaY * 0.055f));
        endG();
        repaint();
    }
    void mouseDoubleClick (const MouseEvent&) override
    {
        beginG();
        applyG (par2 != nullptr ? 0.5f : (par != nullptr ? par->getDefaultValue() : 0.5f));
        endG();
        repaint();
    }

private:
    float norm() const
    {
        if (par == nullptr) return 0.5f;
        if (par2 == nullptr) return par->getValue();
        const float l = par->getValue(), nz = par2->getValue();
        const float s = l + nz;
        return s < 0.002f ? 0.5f : jlimit (0.0f, 1.0f, nz / s);
    }
    void beginG()
    {
        if (par != nullptr) par->beginChangeGesture();
        if (par2 != nullptr) par2->beginChangeGesture();
    }
    void applyG (float n)
    {
        if (par2 != nullptr)
        {
            par->setValueNotifyingHost (1.0f - n);
            par2->setValueNotifyingHost (n);
        }
        else if (par != nullptr)
            par->setValueNotifyingHost (n);
    }
    void endG()
    {
        if (par != nullptr) par->endChangeGesture();
        if (par2 != nullptr) par2->endChangeGesture();
    }

    Prophet5Processor& proc;
    RangedAudioParameter* par = nullptr;
    RangedAudioParameter* par2 = nullptr;
    float r;
    bool dragging = false;
    float dragStartNorm = 0.0f, accum = 0.0f, lastY = 0.0f;
};

//==============================================================================
// Hardware toggle switch bound to a bool parameter
//==============================================================================
void paintToggleBody (Graphics& g, float w, float h, bool on, bool activeFlash = false)
{
    g.setColour (Colour (0x77000000));
    g.fillRoundedRectangle (1.5f, 2.5f, w - 2.5f, h - 3.0f, 5.0f);

    const Rectangle<float> bezel (1.0f, 0.5f, w - 2.0f, h - 2.0f);
    g.setGradientFill (ColourGradient (Colour (0xff46494d), bezel.getX(), bezel.getY(),
                                       Colour (0xff141517), bezel.getX(), bezel.getBottom(), false));
    g.fillRoundedRectangle (bezel, 4.8f);
    g.setColour (Colour (0xff696d71));
    g.drawRoundedRectangle (bezel, 4.8f, 1.0f);
    g.setColour (Colour (0x33ffffff));
    g.drawLine (bezel.getX() + 4.0f, bezel.getY() + 1.3f, bezel.getRight() - 4.0f, bezel.getY() + 1.3f, 0.8f);

    // recessed gate
    const float cx = w * 0.5f;
    const Rectangle<float> slot (cx - 8.5f, 6.0f, 17.0f, h - 12.0f);
    g.setColour (Colour (0xff050607));
    g.fillRoundedRectangle (slot, 3.5f);
    g.setColour (Colour (0x55000000));
    g.drawRoundedRectangle (slot, 3.5f, 1.2f);

    // moving paddle
    const float pw = 16.0f, ph = (h - 12.0f) * 0.50f;
    const float py = on ? 6.5f : h - 6.5f - ph;
    const Rectangle<float> lever (cx - pw * 0.5f, py, pw, ph);
    g.setColour (Colour (0x99000000));
    g.fillRoundedRectangle (lever.translated (0.5f, 1.4f), 3.2f);
    g.setGradientFill (ColourGradient (Colour (0xff3c3f43), lever.getX(), lever.getY(),
                                       Colour (0xff070809), lever.getX(), lever.getBottom(), false));
    g.fillRoundedRectangle (lever, 3.2f);
    g.setColour (Colour (0xff5c6064));
    g.drawRoundedRectangle (lever, 3.2f, 0.8f);
    g.setColour (Colour (0x44ffffff));
    g.drawLine (lever.getX() + 2.5f, lever.getY() + 1.6f, lever.getRight() - 2.5f, lever.getY() + 1.6f, 0.8f);
    for (int i = 0; i < 3; ++i)
    {
        const float ly = lever.getY() + ph * (0.34f + 0.16f * (float) i);
        g.setColour (Colour (0x66000000));
        g.drawLine (lever.getX() + 2.2f, ly, lever.getRight() - 2.2f, ly, 0.9f);
    }

    // small status pip (kept restrained, like the panel jewels)
    const float px = w - 5.2f, py2 = 5.2f;
    g.setColour (on || activeFlash ? Colour (0xffffb45a) : Colour (0xff2b2d30));
    g.fillEllipse (px - 1.5f, py2 - 1.5f, 3.0f, 3.0f);
    if (on || activeFlash)
    {
        g.setColour (Colour (0x44ffbe6a));
        g.fillEllipse (px - 3.2f, py2 - 3.2f, 6.4f, 6.4f);
        g.setColour (Colour (0xffffcf8a));
        g.fillEllipse (px - 1.2f, py2 - 1.2f, 2.4f, 2.4f);
    }
}

class P5Switch : public Component, public SettableTooltipClient
{
public:
    P5Switch (Prophet5Processor& processor, const char* paramId)
        : proc (processor), par (proc.apvts.getParameter (paramId))
    {
        if (par != nullptr) setTooltip (par->getName (64));
        setMouseCursor (MouseCursor::PointingHandCursor);
    }
    bool on() const { return par != nullptr && par->getValue() >= 0.5f; }
    void paint (Graphics& g) override { paintToggleBody (g, (float) getWidth(), (float) getHeight(), on()); }
    void mouseDown (const MouseEvent&) override
    {
        if (par == nullptr) return;
        par->beginChangeGesture();
        par->setValueNotifyingHost (on() ? 0.0f : 1.0f);
        par->endChangeGesture();
        repaint();
    }
private:
    Prophet5Processor& proc;
    RangedAudioParameter* par = nullptr;
};

class P5MomentarySwitch : public Component, public SettableTooltipClient, private Timer
{
public:
    P5MomentarySwitch (Prophet5Processor& processor, std::function<void()> cb, const String& tip)
        : proc (processor), onClick (std::move (cb))
    {
        setTooltip (tip);
        setMouseCursor (MouseCursor::PointingHandCursor);
    }
    void paint (Graphics& g) override { paintToggleBody (g, (float) getWidth(), (float) getHeight(), false, active); }
    void mouseDown (const MouseEvent&) override
    {
        active = true;
        repaint();
        if (onClick) onClick();
        startTimer (180);
    }
private:
    void timerCallback() override { active = false; stopTimer(); repaint(); }
    Prophet5Processor& proc;
    std::function<void()> onClick;
    bool active = false;
};

//==============================================================================
// Multi-position waveform selector built from tiny plastic rockers under printed icons
//==============================================================================
class P5ShapeSwitch : public Component, public SettableTooltipClient
{
public:
    enum Kind { kLfo, kOscA, kOscB };

    P5ShapeSwitch (Prophet5Processor& processor, Kind k)
        : proc (processor), kind (k)
    {
        setMouseCursor (MouseCursor::PointingHandCursor);
        setTooltip (k == kLfo ? "LFO Shape" : (k == kOscA ? "Oscillator A Shape" : "Oscillator B Shape"));
    }

    int count() const { return kind == kOscA ? 2 : 3; }
    int index() const
    {
        auto B = [this](const char* id) { return proc.apvts.getParameter (id)->getValue() >= 0.5f; };
        if (kind == kLfo)
        {
            auto* p = proc.apvts.getParameter (ids::lfoShape);
            return jlimit (0, 2, (int) std::lround (p->getValue() * 2.0f));
        }
        if (kind == kOscA)
            return (B (ids::oscAPulse) && ! B (ids::oscASaw)) ? 1 : 0;
        if (B (ids::oscBPulse)) return 2;
        if (B (ids::oscBTri)) return 1;
        return 0;
    }

    void paint (Graphics& g) override
    {
        const float w = (float) getWidth();
        const int n = count();
        const float seg = w / (float) n;
        const int cur = index();
        const int icons[3] = { 0, kind == kOscA ? 2 : 1, 2 };

        for (int i = 0; i < n; ++i)
        {
            const float cx = seg * ((float) i + 0.5f);
            drawWaveIcon (g, icons[i], Rectangle<float> (cx - 9.0f, 3.0f, 18.0f, 11.0f),
                          i == cur ? Colour (0xfffffdf6) : Colour (0x88a9acad), i == cur ? 1.75f : 1.2f);
            // printed index dot
            g.setColour (i == cur ? Colour (0xffffffff) : Colour (0x55ffffff));
            g.fillEllipse (cx - 1.2f, 22.0f, 2.4f, 2.4f);
        }

        const Rectangle<float> slot (1.0f, 32.0f, w - 2.0f, 20.0f);
        g.setColour (Colour (0x77000000));
        g.fillRoundedRectangle (slot.translated (0.8f, 1.5f), 6.0f);
        g.setGradientFill (ColourGradient (Colour (0xff3a3d41), slot.getX(), slot.getY(),
                                           Colour (0xff121315), slot.getX(), slot.getBottom(), false));
        g.fillRoundedRectangle (slot, 5.5f);
        g.setColour (Colour (0xff55595d));
        g.drawRoundedRectangle (slot, 5.5f, 1.0f);

        const Rectangle<float> gate (4.0f, 34.5f, w - 8.0f, 15.0f);
        g.setColour (Colour (0xff060708));
        g.fillRoundedRectangle (gate, 4.0f);

        const float kw = seg - 5.0f;
        const Rectangle<float> lever (seg * (float) cur + 2.5f, 32.5f, kw, 19.0f);
        g.setColour (Colour (0xaa000000));
        g.fillRoundedRectangle (lever.translated (0.7f, 1.2f), 3.5f);
        g.setGradientFill (ColourGradient (Colour (0xff474b4f), lever.getX(), lever.getY(),
                                           Colour (0xff0b0c0e), lever.getX(), lever.getBottom(), false));
        g.fillRoundedRectangle (lever, 3.5f);
        g.setColour (Colour (0xff666a6e));
        g.drawRoundedRectangle (lever, 3.5f, 0.8f);
        g.setColour (Colour (0x55ffffff));
        g.drawLine (lever.getX() + 3.0f, lever.getY() + 1.5f, lever.getRight() - 3.0f, lever.getY() + 1.5f, 0.8f);
        g.setColour (Colour (0xfffffdf4));
        g.fillRoundedRectangle (lever.getCentreX() - 3.5f, lever.getCentreY() - 0.9f, 7.0f, 1.8f, 0.8f);
    }

    void mouseDown (const MouseEvent& e) override
    {
        const int n = count();
        const float seg = (float) getWidth() / (float) n;
        int segIdx = jlimit (0, n - 1, (int) (e.position.x / seg));
        if (segIdx == index()) segIdx = (segIdx + 1) % n;
        setIndex (segIdx);
        repaint();
    }

    void setIndex (int idx)
    {
        auto setB = [this](const char* id, bool v)
        {
            auto* p = proc.apvts.getParameter (id);
            p->beginChangeGesture();
            p->setValueNotifyingHost (v ? 1.0f : 0.0f);
            p->endChangeGesture();
        };
        if (kind == kLfo)
        {
            auto* p = proc.apvts.getParameter (ids::lfoShape);
            p->beginChangeGesture();
            p->setValueNotifyingHost ((float) idx / 2.0f);
            p->endChangeGesture();
        }
        else if (kind == kOscA)
        {
            setB (ids::oscASaw, idx == 0);
            setB (ids::oscAPulse, idx == 1);
        }
        else
        {
            setB (ids::oscBSaw, idx == 0);
            setB (ids::oscBTri, idx == 1);
            setB (ids::oscBPulse, idx == 2);
        }
    }

private:
    Prophet5Processor& proc;
    Kind kind;
};

//==============================================================================
// Programmer: push buttons, two-digit 7-seg display, program keys
//==============================================================================
class P5MomentaryButton : public Component, public SettableTooltipClient
{
public:
    enum Style { kDark, kOrange, kLight };
    P5MomentaryButton (std::function<void()> cb, const String& text, std::vector<String> lines, Style st, const String& tip)
        : onClick (std::move (cb)), labelLines (std::move (lines)), style (st)
    {
        setTooltip (tip);
        setMouseCursor (MouseCursor::PointingHandCursor);
    }

    void paint (Graphics& g) override
    {
        const float w = (float) getWidth();
        const float bw = w - 8.0f, bh = 44.0f;
        const Rectangle<float> body (4.0f, 0.0f, bw, bh);
        g.setColour (Colour (0x88000000));
        g.fillRoundedRectangle (body.translated (1.0f, 2.0f), 4.0f);

        Colour top, bot, edge, glint;
        if (style == kOrange) { top = Colour (0xffffa35c); bot = Colour (0xffd4521c); edge = Colour (0xff54200d); glint = Colour (0xffffd2ad); }
        else if (style == kLight) { top = Colour (0xffe7e8e4); bot = Colour (0xff9ea1a1); edge = Colour (0xff404346); glint = Colour (0xffffffff); }
        else { top = Colour (0xff74777a); bot = Colour (0xff2b2d2f); edge = Colour (0xff121314); glint = Colour (0xffb9bdc0); }

        g.setGradientFill (ColourGradient (top, body.getX(), body.getY(), bot, body.getX(), body.getBottom(), false));
        g.fillRoundedRectangle (body, 3.5f);
        g.setColour (edge);
        g.drawRoundedRectangle (body.reduced (0.4f), 3.5f, 1.1f);
        g.setColour (glint.withAlpha (0.55f));
        g.drawLine (body.getX() + 4.0f, body.getY() + 1.8f, body.getRight() - 4.0f, body.getY() + 1.8f, 1.0f);
        g.setColour (Colour (0x22000000));
        g.fillRect (body.getX() + 2.5f, body.getBottom() - 4.2f, body.getWidth() - 5.0f, 2.4f);

        g.setFont (silkFont (8.1f, true));
        g.setColour (cSilk);
        for (size_t i = 0; i < labelLines.size(); ++i)
        {
            const float cy = bh + 10.5f + (float) i * 10.8f;
            g.drawText (labelLines[i], Rectangle<float> (0.0f, cy - 5.5f, w, 11.0f), Justification::centred, false);
        }
    }

    void mouseDown (const MouseEvent&) override { if (onClick) onClick(); }

private:
    std::function<void()> onClick;
    std::vector<String> labelLines;
    Style style;
};

class P5ProgKey : public Component, public SettableTooltipClient
{
public:
    P5ProgKey (int i) : index (i) { setMouseCursor (MouseCursor::PointingHandCursor); }
    std::function<void()> onClick;
    std::function<bool()> activeFn;

    bool active() const { return activeFn ? activeFn() : false; }

    void paint (Graphics& g) override
    {
        const float w = (float) getWidth();
        const float cx = w * 0.5f;
        const bool on = active();

        g.setFont (silkFont (8.5f, true));
        g.setColour (cSilk);
        g.drawText (String (index + 1), Rectangle<float> (0.0f, 0.0f, w, 11.0f), Justification::centred, false);

        // LED
        if (on)
        {
            g.setColour (Colour (0x44ff5a34));
            g.fillEllipse (cx - 7.0f, 10.0f, 14.0f, 14.0f);
            g.setColour (Colour (0xffff6c46));
            g.fillEllipse (cx - 3.4f, 13.6f, 6.8f, 6.8f);
            g.setColour (Colour (0xffffd9c2));
            g.fillEllipse (cx - 1.6f, 15.2f, 2.4f, 2.4f);
        }
        else
        {
            g.setColour (Colour (0xff1c0e0b));
            g.fillEllipse (cx - 4.0f, 13.0f, 8.0f, 8.0f);
            g.setColour (Colour (0xff4a2219));
            g.fillEllipse (cx - 3.4f, 13.6f, 6.8f, 6.8f);
        }

        // key cap
        const Rectangle<float> body (4.0f, 26.0f, w - 8.0f, 44.0f);
        g.setColour (Colour (0x88000000));
        g.fillRoundedRectangle (body.translated (1.0f, 2.0f), 3.2f);
        const Colour top = on ? Colour (0xffe4e4de) : Colour (0xffd9d9d4);
        const Colour bot = on ? Colour (0xff8d9090) : Colour (0xff939696);
        g.setGradientFill (ColourGradient (top, body.getX(), body.getY(), bot, body.getX(), body.getBottom(), false));
        g.fillRoundedRectangle (body, 3.0f);
        g.setColour (Colour (0xff343638));
        g.drawRoundedRectangle (body.reduced (0.4f), 3.0f, 1.0f);
        g.setColour (Colour (0x88ffffff));
        g.drawLine (body.getX() + 3.5f, body.getY() + 1.8f, body.getRight() - 3.5f, body.getY() + 1.8f, 0.9f);
        g.setColour (Colour (0x22000000));
        g.fillRect (body.getX() + 2.2f, body.getBottom() - 4.6f, body.getWidth() - 4.4f, 2.6f);
    }

    void mouseDown (const MouseEvent&) override { if (onClick) onClick(); }

private:
    int index;
};

void seg7 (Graphics& g, int d, Rectangle<float> r, Colour c, bool dim)
{
    static const bool segs[10][7] = {
        {1,1,1,1,1,1,0}, {0,1,1,0,0,0,0}, {1,1,0,1,1,0,1}, {1,1,1,1,0,0,1}, {0,1,1,0,0,1,1},
        {1,0,1,1,0,1,1}, {1,0,1,1,1,1,1}, {1,1,1,0,0,0,0}, {1,1,1,1,1,1,1}, {1,1,1,1,0,1,1}
    };
    const float x = r.getX(), y = r.getY(), w = r.getWidth(), h = r.getHeight();
    const float t = w * 0.19f, gap = w * 0.045f;
    auto bar = [&g, t] (float bx, float by, float bw, float bh) { g.fillRoundedRectangle (bx, by, bw, bh, t * 0.42f); };
    const bool* s = segs[jlimit (0, 9, d)];

    if (dim)
    {
        g.setColour (c.withAlpha (0.32f));
        if (s[0]) bar (x + t, y, w - 2.0f * t, t);
        if (s[1]) bar (x + w - t, y + t, t, h * 0.5f - t * 0.5f - gap);
        if (s[2]) bar (x + w - t, y + h * 0.5f + t * 0.5f + gap, t, h * 0.5f - t * 0.5f - gap);
        if (s[3]) bar (x + t, y + h - t, w - 2.0f * t, t);
        if (s[4]) bar (x, y + h * 0.5f + t * 0.5f + gap, t, h * 0.5f - t * 0.5f - gap);
        if (s[5]) bar (x, y + t, t, h * 0.5f - t * 0.5f - gap);
        if (s[6]) bar (x + t, y + h * 0.5f - t * 0.5f, w - 2.0f * t, t);
        return;
    }

    g.setColour (c.withAlpha (0.22f));
    bar (x + t, y, w - 2.0f * t, t);
    g.setColour (c);
    if (s[0]) bar (x + t, y, w - 2.0f * t, t);
    if (s[1]) bar (x + w - t, y + t, t, h * 0.5f - t * 0.5f - gap);
    if (s[2]) bar (x + w - t, y + h * 0.5f + t * 0.5f + gap, t, h * 0.5f - t * 0.5f - gap);
    if (s[3]) bar (x + t, y + h - t, w - 2.0f * t, t);
    if (s[4]) bar (x, y + h * 0.5f + t * 0.5f + gap, t, h * 0.5f - t * 0.5f - gap);
    if (s[5]) bar (x, y + t, t, h * 0.5f - t * 0.5f - gap);
    if (s[6]) bar (x + t, y + h * 0.5f - t * 0.5f, w - 2.0f * t, t);
}

class P5Display : public Component
{
public:
    P5Display (Prophet5Processor& processor, std::function<int()> bankGetter)
        : proc (processor), getBank (std::move (bankGetter)) {}

    void paint (Graphics& g) override
    {
        const float w = (float) getWidth(), h = (float) getHeight();
        const Rectangle<float> glass (0.0f, 0.0f, w, h);
        g.setColour (Colour (0x99000000));
        g.fillRoundedRectangle (glass.translated (1.2f, 2.0f), 5.0f);
        g.setGradientFill (ColourGradient (Colour (0xff261514), 0.0f, 0.0f, Colour (0xff0b0606), 0.0f, h, false));
        g.fillRoundedRectangle (glass, 4.5f);
        g.setColour (Colour (0xff030303));
        g.drawRoundedRectangle (glass.reduced (0.5f), 4.5f, 2.2f);
        g.setColour (Colour (0xff54504c));
        g.drawRoundedRectangle (glass.reduced (2.3f), 3.2f, 0.8f);

        // faint reflections on glass
        {
            Path refl;
            refl.startNewSubPath (6.0f, 5.0f);
            refl.lineTo (w * 0.55f, 5.0f);
            refl.lineTo (w * 0.36f, h - 6.0f);
            refl.lineTo (6.0f, h - 6.0f);
            refl.closeSubPath();
            g.setColour (Colour (0x0fffffff));
            g.fillPath (refl);
        }

        const int bank = jlimit (0, kNumBanks - 1, getBank());
        const int cur = proc.getCurrentPatchIndex();
        const bool manual = proc.isManual();
        const int tens = bank + 1;
        const int units = (cur % kProgramsPerBank) + 1;

        const float dw = 23.0f, dh = 31.0f;
        const Rectangle<float> rT (18.0f, 7.5f, dw, dh);
        const Rectangle<float> rU (41.0f, 7.5f, dw, dh);
        const Colour red (0xffff5a33);
        seg7 (g, tens, rT, red, manual);
        if (! manual)
            seg7 (g, units, rU, red, false);
        else
        {
            // unlit tubes
            g.setColour (Colour (0xff35100b));
            g.fillRoundedRectangle (rU.getX() + 5.0f, rU.getCentreY() - 1.5f, dw - 10.0f, 3.0f, 1.0f);
        }
    }

private:
    Prophet5Processor& proc;
    std::function<int()> getBank;
};

//==============================================================================
// Pitch / Mod wheel
//==============================================================================
class P5Wheel : public Component, private Timer
{
public:
    P5Wheel (Prophet5Processor& processor, bool isPitch)
        : proc (processor), pitch (isPitch)
    {
        setMouseCursor (MouseCursor::UpDownResizeCursor);
        value = readMidiValue();
        startTimerHz (30);
    }

    void paint (Graphics& g) override
    {
        if (! dragging) value = readMidiValue();
        const float w = (float) getWidth(), h = (float) getHeight();
        const float cx = w * 0.5f;
        const float slotTop = 4.0f, slotH = h - 34.0f;
        const Rectangle<float> slot (cx - 23.0f, slotTop, 46.0f, slotH);

        g.setColour (Colour (0x99000000));
        g.fillRoundedRectangle (slot.translated (1.5f, 2.0f), 16.0f);
        g.setGradientFill (ColourGradient (Colour (0xff34373b), slot.getX(), slot.getY(),
                                           Colour (0xff0b0c0e), slot.getX(), slot.getBottom(), false));
        g.fillRoundedRectangle (slot, 15.0f);
        g.setColour (Colour (0xff5f6368));
        g.drawRoundedRectangle (slot, 15.0f, 1.2f);

        const Rectangle<float> gate (cx - 19.0f, slotTop + 5.0f, 38.0f, slotH - 10.0f);
        {
            Graphics::ScopedSaveState ss (g);
            Path clipP;
            clipP.addRoundedRectangle (gate, 12.0f);
            g.reduceClipRegion (clipP);
            g.setColour (Colour (0xff030405));
            g.fillRect (gate);

            const float t = pitch ? clampf ((value + 1.0f) * 0.5f, 0.0f, 1.0f) : clampf (value, 0.0f, 1.0f);
            const float wheelH = 92.0f;
            const float wy = gate.getBottom() - 14.0f - wheelH * 0.5f - t * (gate.getHeight() - 28.0f - wheelH);
            const Rectangle<float> body (cx - 20.0f, wy - wheelH * 0.5f, 40.0f, wheelH);
            g.setColour (Colour (0xaa000000));
            g.fillRoundedRectangle (body.translated (1.5f, 2.5f), 11.0f);
            g.setGradientFill (ColourGradient (Colour (0xff565a5f), body.getX() + 6.0f, body.getY(),
                                               Colour (0xff111214), body.getX() + 8.0f, body.getBottom(), false));
            g.fillRoundedRectangle (body, 11.0f);
            g.setColour (Colour (0xff74787d));
            g.drawRoundedRectangle (body, 11.0f, 1.1f);
            // rubber ribs
            for (int i = 0; i < 14; ++i)
            {
                const float yy = body.getY() + 7.0f + (float) i * (wheelH - 14.0f) / 13.0f;
                g.setColour (Colour (0xcc000000));
                g.drawLine (body.getX() + 3.5f, yy + 1.4f, body.getRight() - 3.5f, yy + 1.4f, 2.0f);
                g.setColour (Colour (0x44ffffff));
                g.drawLine (body.getX() + 3.5f, yy, body.getRight() - 3.5f, yy, 1.1f);
            }
            g.setGradientFill (ColourGradient (Colour (0x66ffffff), body.getX() + 6.0f, body.getY() + 4.0f,
                                               Colour (0x00ffffff), body.getX() + 16.0f, body.getY() + 38.0f, false));
            g.fillRoundedRectangle (body.reduced (2.0f), 9.0f);
            // centre index mark
            g.setColour (Colour (0xffd8d5c9));
            g.fillRoundedRectangle (cx - 6.0f, body.getCentreY() - 1.2f, 12.0f, 2.4f, 1.0f);

            // shadows at top and bottom of recess
            g.setGradientFill (ColourGradient (Colour (0xdd000000), 0.0f, gate.getY(),
                                               Colour (0x00000000), 0.0f, gate.getY() + 24.0f, false));
            g.fillRect (gate.withHeight (24.0f));
            g.setGradientFill (ColourGradient (Colour (0x00000000), 0.0f, gate.getBottom() - 20.0f,
                                               Colour (0xcc000000), 0.0f, gate.getBottom(), false));
            g.fillRect (gate.withTop (gate.getBottom() - 20.0f));
        }

        g.setFont (silkFont (9.2f, true));
        g.setColour (cSilk);
        g.drawText (pitch ? "PITCH" : "MOD", Rectangle<float> (0.0f, h - 22.0f, w, 16.0f), Justification::centred, false);
    }

    void mouseDown (const MouseEvent& e) override
    {
        dragging = true;
        lastY = e.position.y;
        if (e.getNumberOfClicks() >= 2)
        {
            value = 0.0f;
            send();
            repaint();
        }
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (! dragging) return;
        const float dy = e.position.y - lastY;
        lastY = e.position.y;
        if (pitch)
        {
            value = clampf (value - dy / 85.0f, -1.0f, 1.0f);
            proc.uiSetPitchBend (value * 2.0f);
        }
        else
        {
            value = clampf (value - dy / 120.0f, 0.0f, 1.0f);
            proc.uiSetModWheel (value);
        }
        repaint();
    }
    void mouseUp (const MouseEvent&) override
    {
        dragging = false;
        if (pitch)
        {
            value = 0.0f;
            proc.uiSetPitchBend (0.0f);
            repaint();
        }
    }
    void mouseDoubleClick (const MouseEvent&) override
    {
        value = 0.0f;
        send();
        repaint();
    }

private:
    float readMidiValue() const
    {
        // Pitch bend is stored in semitones (+/-2), mod wheel as 0..1.
        return pitch ? clampf (proc.uiPitchBend() / 2.0f, -1.0f, 1.0f)
                     : clampf (proc.uiModWheel(), 0.0f, 1.0f);
    }

    void timerCallback() override
    {
        if (dragging) return;
        const float v = readMidiValue();
        if (std::abs (v - value) > 1.0e-4f)
        {
            value = v;
            repaint();
        }
    }

    void send()
    {
        if (pitch) proc.uiSetPitchBend (0.0f);
        else proc.uiSetModWheel (value);
    }

    Prophet5Processor& proc;
    bool pitch;
    float value = 0.0f;
    bool dragging = false;
    float lastY = 0.0f;
};

//==============================================================================
// 61-note keyboard
//==============================================================================
class P5Keyboard : public Component, private Timer
{
public:
    explicit P5Keyboard (Prophet5Processor& processor) : proc (processor)
    {
        setMouseCursor (MouseCursor::PointingHandCursor);
        startTimerHz (30);
    }
    ~P5Keyboard() override { stopTimer(); }

    static constexpr int firstNote = 36; // C2
    static constexpr int numWhite = 36;  // C2..C7

    static bool isBlack (int n)
    {
        const int s = ((n % 12) + 12) % 12;
        return s == 1 || s == 3 || s == 6 || s == 8 || s == 10;
    }
    static int whiteMidi (int wi)
    {
        static const int off[7] = { 0, 2, 4, 5, 7, 9, 11 };
        return firstNote + (wi / 7) * 12 + off[wi % 7];
    }

    int noteAt (Point<float> p) const
    {
        if (p.y < 0.0f || p.y > (float) getHeight() || p.x < 0.0f || p.x >= (float) getWidth()) return -1;
        const float whiteW = (float) getWidth() / (float) numWhite;
        const float whiteH = (float) getHeight() - 6.0f;
        const float blackW = whiteW * 0.60f;
        const float blackH = whiteH * 0.61f;
        if (p.y < 2.0f + blackH)
        {
            for (int wi = 1; wi < numWhite; ++wi)
            {
                const int n = whiteMidi (wi);
                const int prev = whiteMidi (wi - 1);
                if (n - prev == 2 || n - prev == 1) // boundary may carry a sharp
                {
                    const int sharpMidi = prev + 1;
                    if (! isBlack (sharpMidi)) continue;
                    const float bx = (float) wi * whiteW - blackW * 0.5f;
                    if (p.x >= bx && p.x <= bx + blackW) return sharpMidi;
                }
            }
        }
        const int wi = jlimit (0, numWhite - 1, (int) (p.x / whiteW));
        return whiteMidi (wi);
    }

    void mouseDown (const MouseEvent& e) override { pressAt (e.position); }
    void mouseDrag (const MouseEvent& e) override { pressAt (e.position); }
    void mouseUp (const MouseEvent&) override
    {
        if (held >= 0) { proc.uiNoteOff (held); held = -1; repaint(); }
    }

    void paint (Graphics& g) override
    {
        const float w = (float) getWidth(), h = (float) getHeight();
        const float whiteW = w / (float) numWhite;
        const float whiteTop = 4.0f;
        const float whiteH = h - 6.0f;

        // key bed back + felt
        g.setColour (Colour (0xff0f1011));
        g.fillRect (0.0f, 0.0f, w, h);
        g.setColour (Colour (0xff271b16));
        g.fillRect (0.0f, 0.0f, w, 5.0f);

        // white keys
        for (int i = 0; i < numWhite; ++i)
        {
            const int note = whiteMidi (i);
            const float x = (float) i * whiteW;
            const Rectangle<float> r (x + 0.35f, whiteTop, whiteW - 0.7f, whiteH);
            const float var = 0.02f * std::sin ((float) i * 1.7f);
            const Colour base = Colour (0xfff0ece1).interpolatedWith (Colour (0xffe6e1d5), 0.5f + var * 8.0f);
            g.setGradientFill (ColourGradient (base.brighter (0.035f), x, r.getY(),
                                               base.darker (0.075f), x, r.getBottom(), false));
            g.fillRoundedRectangle (r, 2.2f);
            g.setColour (Colour (0xff6f6c63));
            g.drawLine (x + whiteW - 0.4f, whiteTop + 2.0f, x + whiteW - 0.4f, r.getBottom() - 2.0f, 0.9f);
            g.setColour (Colour (0x66ffffff));
            g.drawLine (x + 2.0f, whiteTop + 2.0f, x + whiteW - 2.5f, whiteTop + 2.0f, 0.9f);
            g.setGradientFill (ColourGradient (Colour (0x18000000), x, r.getBottom() - 16.0f,
                                               Colour (0x00000000), x, r.getBottom() - 36.0f, false));
            g.fillRect (x + 1.0f, r.getBottom() - 16.0f, whiteW - 2.0f, 14.0f);

            const float env = jmax (proc.uiKeyEnv (note), (note == held) ? 0.75f : 0.0f);
            if (env > 0.01f)
            {
                const float a = clampf (env, 0.0f, 1.0f);
                g.setGradientFill (ColourGradient (Colour (0xffffc15a).withAlpha (0.62f * a), x, r.getY(),
                                                   Colour (0xffde7c22).withAlpha (0.42f * a), x, r.getBottom(), false));
                g.fillRoundedRectangle (r.reduced (0.7f), 2.2f);
            }
        }

        // black keys
        const float blackW = whiteW * 0.60f;
        const float blackH = whiteH * 0.61f;
        for (int wi = 1; wi < numWhite; ++wi)
        {
            const int n = whiteMidi (wi), prev = whiteMidi (wi - 1);
            if (! (n - prev == 2 || n - prev == 1)) continue;
            const int m = prev + 1;
            if (! isBlack (m)) continue;
            const float bx = (float) wi * whiteW - blackW * 0.5f;
            const Rectangle<float> r (bx, whiteTop, blackW, blackH);

            // cast shadow onto whites
            g.setColour (Colour (0x33000000));
            g.fillRoundedRectangle (r.translated (2.2f, 2.0f).reduced (0.0f, 0.0f), 3.2f);
            g.setColour (Colour (0x22000000));
            g.fillRoundedRectangle (r.translated (4.0f, 4.0f), 4.0f);

            Path p;
            p.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), 3.2f);
            g.setGradientFill (ColourGradient (Colour (0xff151719), r.getX(), r.getY(),
                                               Colour (0xff050607), r.getX(), r.getBottom(), false));
            g.fillPath (p);
            // side sheen
            g.setGradientFill (ColourGradient (Colour (0x00000000), r.getX(), 0.0f,
                                               Colour (0x553d4145), r.getRight() - r.getWidth() * 0.28f, r.getBottom(), false));
            g.fillPath (p);

            // top glossy bevel
            const Rectangle<float> face (r.getX() + 2.2f, r.getY() + 2.0f, r.getWidth() - 4.4f, r.getHeight() * 0.72f);
            g.setGradientFill (ColourGradient (Colour (0x663a3e42), face.getX(), face.getY(),
                                               Colour (0x00000000), face.getX(), face.getBottom(), false));
            g.fillRoundedRectangle (face, 3.0f);
            g.setColour (Colour (0x55b8bdc2));
            g.drawLine (r.getX() + 3.0f, r.getY() + 1.6f, r.getRight() - 3.0f, r.getY() + 1.6f, 0.9f);
            g.setColour (Colour (0x88000000));
            g.drawLine (r.getRight() - 1.0f, r.getY() + 4.0f, r.getRight() - 1.0f, r.getBottom() - 5.0f, 1.3f);
            g.setColour (Colour (0xff303336));
            g.drawRoundedRectangle (r, 3.2f, 0.8f);

            const float env = jmax (proc.uiKeyEnv (m), (m == held) ? 0.75f : 0.0f);
            if (env > 0.01f)
            {
                const float a = clampf (env, 0.0f, 1.0f);
                g.setGradientFill (ColourGradient (Colour (0xffffb64a).withAlpha (0.55f * a), r.getX(), r.getY(),
                                                   Colour (0xffcf6e1a).withAlpha (0.38f * a), r.getX(), r.getBottom(), false));
                g.fillRoundedRectangle (r.reduced (0.8f), 3.0f);
            }
        }

        // subtle top shadow from the wooden rail above
        g.setGradientFill (ColourGradient (Colour (0x99000000), 0.0f, 0.0f,
                                           Colour (0x00000000), 0.0f, 16.0f, false));
        g.fillRect (0.0f, 0.0f, w, 16.0f);
    }

private:
    void pressAt (Point<float> p)
    {
        const int n = noteAt (p);
        if (n == held) return;
        if (held >= 0) proc.uiNoteOff (held);
        held = n;
        if (held >= 0) proc.uiNoteOn (held);
        repaint();
    }

    void timerCallback() override
    {
        bool any = held >= 0;
        if (! any)
        {
            for (int n = firstNote; n <= firstNote + 60; ++n)
                if (proc.uiKeyEnv (n) > 0.004f) { any = true; break; }
        }
        if (any || wasActive) repaint();
        wasActive = any;
    }

    Prophet5Processor& proc;
    int held = -1;
    bool wasActive = false;
};

//==============================================================================
// Background artwork (wood, metal panel, silkscreen)
//==============================================================================
void drawKeyboardBed (Graphics& g)
{
    // shadow beneath wood strip
    g.setGradientFill (ColourGradient (Colour (0xaa000000), 0.0f, 548.0f, Colour (0x00000000), 0.0f, 574.0f, false));
    g.fillRect (40.0f, 548.0f, 1880.0f, 26.0f);

    // recessed black key-bed base
    g.setColour (Colour (0xff151617));
    g.fillRoundedRectangle (52.0f, 556.0f, 1888.0f, 286.0f, 6.0f);

    // wheel panel
    const Rectangle<float> wp (58.0f, 562.0f, 188.0f, 274.0f);
    g.setGradientFill (ColourGradient (Colour (0xff222528), wp.getX(), wp.getY(),
                                       Colour (0xff101113), wp.getX(), wp.getBottom(), false));
    g.fillRoundedRectangle (wp, 10.0f);
    g.setColour (Colour (0xffd0cec6));
    g.drawRoundedRectangle (wp, 10.0f, 1.7f);
    g.setColour (Colour (0xff3d4044));
    g.drawRoundedRectangle (wp.reduced (3.0f), 8.0f, 1.0f);

    // top ticks above wheels
    g.setColour (Colour (0xffe8e6dd));
    g.drawLine (96.0f, 577.0f, 102.0f, 573.0f, 1.4f);
    g.drawLine (102.0f, 573.0f, 108.0f, 577.0f, 1.4f);
    g.drawLine (180.0f, 577.0f, 186.0f, 573.0f, 1.4f);
    g.drawLine (186.0f, 573.0f, 192.0f, 577.0f, 1.4f);

    // dark frame around keys
    g.setColour (Colour (0xff08090a));
    g.fillRect (248.0f, 556.0f, 7.0f, 280.0f);
    g.setColour (Colour (0xffc9c6bc));
    g.drawLine (251.5f, 560.0f, 251.5f, 834.0f, 1.2f);
}

Image buildBackgroundImage()
{
    Image img (Image::RGB, kCanvasW, kCanvasH, true);
    Graphics g (img);
    g.fillAll (Colour (0xff0c0a08));

    // walnut cabinet
    paintWood (g, Rectangle<float> (4.0f, 4.0f, 1952.0f, 852.0f), 0x50524f50, false);

    // panel shadow onto wood
    g.setGradientFill (ColourGradient (Colour (0xcc000000), 0.0f, 468.0f, Colour (0x00000000), 0.0f, 484.0f, false));
    g.fillRect (28.0f, 468.0f, 1904.0f, 16.0f);

    // metal panel
    const Rectangle<float> pr (kPanelX, kPanelY, kPanelW, kPanelH);
    {
        Graphics::ScopedSaveState ss (g);
        Path clip;
        clip.addRoundedRectangle (pr, 3.5f);
        g.reduceClipRegion (clip);
        g.setGradientFill (ColourGradient (Colour (0xff363a3f), 0.0f, kPanelY,
                                           Colour (0xff272b2f), 0.0f, kPanelY + kPanelH, false));
        g.fillRect (pr);

        // fine powder-coat / brushed texture
        Random rng (0x50524f50);
        for (int i = 0; i < 4200; ++i)
        {
            const float x = kPanelX + rng.nextFloat() * kPanelW;
            const float y = kPanelY + rng.nextFloat() * kPanelH;
            const bool light = rng.nextFloat() > 0.5f;
            g.setColour ((light ? Colour (0xffb8c0c8) : Colour (0xff050607)).withAlpha (0.018f + rng.nextFloat() * 0.04f));
            if (rng.nextFloat() > 0.75f) g.fillRect (x, y, 2.0f + rng.nextFloat() * 16.0f, 0.7f);
            else g.fillEllipse (x, y, 1.2f, 1.2f);
        }
        // soft top sheen & lower vignette
        g.setGradientFill (ColourGradient (Colour (0x18ffffff), 0.0f, kPanelY,
                                           Colour (0x00000000), 0.0f, kPanelY + 150.0f, false));
        g.fillRect (pr.withHeight (150.0f));
        g.setGradientFill (ColourGradient (Colour (0x00000000), 0.0f, kPanelY + kPanelH - 110.0f,
                                           Colour (0x55000000), 0.0f, kPanelY + kPanelH, false));
        g.fillRect (pr.withTop (kPanelY + kPanelH - 110.0f));
    }
    // panel bevel
    g.setColour (Colour (0xff0a0a0b));
    g.drawRoundedRectangle (pr.reduced (0.8f), 3.5f, 2.0f);
    g.setColour (Colour (0x33ffffff));
    g.drawLine (pr.getX() + 4.0f, pr.getY() + 1.6f, pr.getRight() - 4.0f, pr.getY() + 1.6f, 1.0f);

    // corner fasteners
    for (Point<int> c : { Point<int> (38, 30), Point<int> (1922, 30), Point<int> (38, 454), Point<int> (1922, 454) })
    {
        g.setColour (Colour (0xff0b0c0d));
        g.fillEllipse ((float) c.x - 4.5f, (float) c.y - 4.5f, 9.0f, 9.0f);
        g.setColour (Colour (0xff4e5256));
        g.drawEllipse ((float) c.x - 4.0f, (float) c.y - 4.0f, 8.0f, 8.0f, 0.9f);
        g.setColour (Colour (0xff1c1e20));
        g.drawLine ((float) c.x - 2.2f, (float) c.y - 1.8f, (float) c.x + 2.2f, (float) c.y + 1.8f, 1.2f);
    }

    // ---------------- silkscreen: frames ----------------
    drawGroupFrame (g, 46.0f, 36.0f, 372.0f, 118.0f, "POLY-MOD");
    drawGroupFrame (g, 46.0f, 164.0f, 372.0f, 108.0f, "LFO");
    drawGroupFrame (g, 46.0f, 282.0f, 372.0f, 166.0f, "WHEEL-MOD");
    drawGroupFrame (g, 436.0f, 36.0f, 450.0f, 118.0f, "OSCILLATOR A");
    drawGroupFrame (g, 436.0f, 164.0f, 450.0f, 140.0f, "OSCILLATOR B");
    drawGroupFrame (g, 898.0f, 36.0f, 252.0f, 118.0f, "MIXER");
    drawGroupFrame (g, 1162.0f, 36.0f, 340.0f, 268.0f, "FILTER");
    drawGroupFrame (g, 1690.0f, 36.0f, 196.0f, 112.0f, "CASSETTE");
    drawGroupFrame (g, 1514.0f, 158.0f, 374.0f, 146.0f, "AMPLIFIER");
    drawGroupFrame (g, 694.0f, 316.0f, 806.0f, 132.0f, "PROGRAMMER");

    // ---------------- silkscreen: labels ----------------
    // Poly-Mod
    drawCentered (g, "FREQ A", 252.0f, 57.0f, 8.0f, cSilk);
    drawCentered (g, "PW A", 318.0f, 57.0f, 8.0f, cSilk);
    drawCentered (g, "FILTER", 382.0f, 57.0f, 8.0f, cSilk);
    drawCentered (g, "FILT ENV", 102.0f, 132.0f, 8.0f, cSilk);
    drawCentered (g, "OSC B", 176.0f, 132.0f, 8.0f, cSilk);
    drawLineCaption (g, 60.0f, 216.0f, 144.0f, "SOURCE AMOUNT", 7.8f);
    drawLineCaption (g, 236.0f, 404.0f, 144.0f, "DESTINATION", 7.8f);

    // LFO
    drawCentered (g, "FREQUENCY", 106.0f, 259.0f, 8.0f, cSilk);
    drawLineCaption (g, 205.0f, 331.0f, 259.0f, "SHAPE", 8.0f);

    // Wheel-Mod
    drawCentered (g, "LFO", 64.0f, 381.0f, 7.8f, cSilk);
    drawCentered (g, "NOISE", 136.0f, 381.0f, 7.8f, cSilk);
    drawCentered (g, "SOURCE MIX", 100.0f, 396.0f, 8.0f, cSilk);
    drawCentered (g, "FREQ A", 160.0f, 313.0f, 7.6f, cSilk);
    drawCentered (g, "FREQ B", 212.0f, 313.0f, 7.6f, cSilk);
    drawCentered (g, "PW A", 264.0f, 313.0f, 7.6f, cSilk);
    drawCentered (g, "PW B", 316.0f, 313.0f, 7.6f, cSilk);
    drawCentered (g, "FILTER", 368.0f, 313.0f, 7.6f, cSilk);
    drawLineCaption (g, 148.0f, 404.0f, 414.0f, "DESTINATION", 7.8f);

    // Oscillator A
    drawCentered (g, "FREQUENCY", 486.0f, 132.0f, 8.2f, cSilk);
    drawLineCaption (g, 566.0f, 638.0f, 132.0f, "SHAPE", 8.0f);
    drawCentered (g, "PULSE WIDTH", 722.0f, 132.0f, 8.2f, cSilk);
    drawCentered (g, "SYNC", 834.0f, 132.0f, 8.2f, cSilk);

    // Oscillator B
    drawCentered (g, "FREQUENCY", 470.0f, 264.0f, 8.0f, cSilk);
    drawCentered (g, "FINE", 546.0f, 264.0f, 8.0f, cSilk);
    drawLineCaption (g, 576.0f, 684.0f, 260.0f, "SHAPE", 7.8f);
    drawCentered (g, "PULSE WIDTH", 730.0f, 264.0f, 8.0f, cSilk);
    drawCentered (g, "LO", 798.0f, 251.0f, 7.2f, cSilk);
    drawCentered (g, "FREQ", 798.0f, 260.0f, 7.2f, cSilk);
    drawCentered (g, "KEYBOARD", 850.0f, 256.0f, 6.6f, cSilk);

    // Glide / Unison
    drawCentered (g, "GLIDE", 486.0f, 428.0f, 9.0f, cSilk);
    drawCentered (g, "UNISON", 618.0f, 408.0f, 8.4f, cSilk);

    // Mixer
    drawCentered (g, "OSC A", 938.0f, 131.0f, 8.4f, cSilk);
    drawCentered (g, "OSC B", 1024.0f, 131.0f, 8.4f, cSilk);
    drawCentered (g, "NOISE", 1110.0f, 131.0f, 8.4f, cSilk);

    // Filter
    drawCentered (g, "CUTOFF", 1202.0f, 132.0f, 8.2f, cSilk);
    drawCentered (g, "RESONANCE", 1288.0f, 132.0f, 8.2f, cSilk);
    drawCentered (g, "ENVELOPE", 1372.0f, 124.0f, 7.6f, cSilk);
    drawCentered (g, "AMOUNT", 1372.0f, 133.0f, 7.6f, cSilk);
    drawCentered (g, "KEYBOARD", 1454.0f, 130.0f, 7.0f, cSilk);
    drawCentered (g, "ATTACK", 1198.0f, 254.0f, 8.4f, cSilk);
    drawCentered (g, "DECAY", 1282.0f, 254.0f, 8.4f, cSilk);
    drawCentered (g, "SUSTAIN", 1366.0f, 254.0f, 8.4f, cSilk);
    drawCentered (g, "RELEASE", 1450.0f, 254.0f, 8.4f, cSilk);

    // Right area
    drawCentered (g, "MASTER TUNE", 1562.0f, 147.0f, 8.6f, cSilk);
    drawCentered (g, "A-440", 1648.0f, 136.0f, 8.0f, cSilk);
    drawCentered (g, "SAVE", 1736.0f, 63.0f, 8.0f, cSilk);
    drawCentered (g, "LOAD", 1838.0f, 63.0f, 8.0f, cSilk);
    drawCentered (g, "TO TAPE", 1736.0f, 133.0f, 7.6f, cSilk);
    drawCentered (g, "FROM TAPE", 1838.0f, 133.0f, 7.6f, cSilk);
    drawCentered (g, "ATTACK", 1562.0f, 254.0f, 8.4f, cSilk);
    drawCentered (g, "DECAY", 1654.0f, 254.0f, 8.4f, cSilk);
    drawCentered (g, "SUSTAIN", 1746.0f, 254.0f, 8.4f, cSilk);
    drawCentered (g, "RELEASE", 1838.0f, 254.0f, 8.4f, cSilk);
    drawCentered (g, "RELEASE", 1558.0f, 406.0f, 8.4f, cSilk);
    drawCentered (g, "VOLUME", 1700.0f, 431.0f, 8.8f, cSilk);
    drawCentered (g, "TUNE", 1832.0f, 406.0f, 8.4f, cSilk);

    // Programmer labels
    drawCentered (g, "BANK", 929.0f, 409.0f, 6.5f, cSilk);
    drawCentered (g, "PROGRAM", 963.0f, 409.0f, 6.5f, cSilk);
    drawLineCaption (g, 1024.0f, 1460.0f, 413.0f, "PROGRAM SELECT", 8.0f);

    // tiny maker mark at the panel foot
    g.setFont (silkFont (7.2f, true));
    g.setColour (Colour (0x66e9e6de));
    g.drawText ("SEATER SATURN", Rectangle<float> (1770.0f, 441.0f, 140.0f, 12.0f), Justification::centredRight, false);

    // ---------------- keyboard bed & wood badge ----------------
    drawKeyboardBed (g);

    // prophet-5 badge
    {
        const Rectangle<float> badge (1668.0f, 484.0f, 194.0f, 48.0f);
        g.setColour (Colour (0x80000000));
        g.fillRoundedRectangle (badge.translated (2.0f, 3.0f), 8.0f);
        g.setGradientFill (ColourGradient (Colour (0xfffbfaf4), badge.getX(), badge.getY(),
                                           Colour (0xffe3dfd2), badge.getX(), badge.getBottom(), false));
        g.fillRoundedRectangle (badge, 8.0f);
        g.setColour (Colour (0x99120f0c));
        g.drawRoundedRectangle (badge.reduced (0.5f), 8.0f, 1.4f);
        g.setColour (Colour (0x88ffffff));
        g.drawRoundedRectangle (badge.reduced (2.2f), 6.0f, 0.8f);
        Font logo (FontOptions ("Georgia", 29.0f, Font::italic | Font::bold).withKerningFactor (-0.02f));
        g.setFont (logo);
        g.setColour (Colour (0xff181614));
        g.drawText ("prophet-5", badge.translated (0.0f, -1.0f), Justification::centred, false);
    }

    // bottom rail highlight
    g.setColour (Colour (0x33000000));
    g.fillRect (40.0f, 842.0f, 1880.0f, 12.0f);
    return img;
}
} // namespace

//==============================================================================
// Editor implementation
//==============================================================================
struct Prophet5Editor::Impl : private Timer
{
    Prophet5Editor& ed;
    Prophet5Processor& proc;
    Image bg;
    TooltipWindow tooltip;
    std::vector<Component*> visuals;
    std::unique_ptr<P5Display> display;
    std::vector<P5ProgKey*> progKeys;
    std::vector<P5Knob*> knobs;
    std::vector<P5Switch*> switches;
    std::vector<P5ShapeSwitch*> shapeSwitches;
    int selectedBank = 0;
    String flashMsg;
    double flashUntil = 0.0;

    Impl (Prophet5Editor& e) : ed (e), proc (e.proc), tooltip (&e, 700)
    {
        bg = buildBackgroundImage();
        buildControls();
    }

    void add (Component* c) { ed.addAndMakeVisible (c); visuals.push_back (c); }

    P5Knob* knob (const char* id, float cx, float cy, float r, const char* blendWith = nullptr)
    {
        auto* k = new P5Knob (proc, id, r, blendWith);
        const int s = k->side();
        k->setBounds ((int) std::lround (cx) - s / 2, (int) std::lround (cy) - s / 2, s, s);
        add (k);
        knobs.push_back (k);
        return k;
    }

    P5Switch* sw (const char* id, float cx, float cy, float w, float h)
    {
        auto* s = new P5Switch (proc, id);
        s->setBounds ((int) std::lround (cx - w * 0.5f), (int) std::lround (cy - h * 0.5f), (int) w, (int) h);
        add (s);
        switches.push_back (s);
        return s;
    }

    P5MomentarySwitch* mom (std::function<void()> cb, const String& tip, float cx, float cy, float w, float h)
    {
        auto* s = new P5MomentarySwitch (proc, std::move (cb), tip);
        s->setBounds ((int) std::lround (cx - w * 0.5f), (int) std::lround (cy - h * 0.5f), (int) w, (int) h);
        add (s);
        return s;
    }

    void buildControls()
    {
        // ---------- knobs ----------
        knob (ids::polyFilterEnv, 102.0f, 86.0f, 22.0f);
        knob (ids::polyOscB,      176.0f, 86.0f, 22.0f);
        knob (ids::lfoRate,       106.0f, 212.0f, 24.0f);
        knob (ids::wheelLfo,      100.0f, 348.0f, 24.0f, ids::wheelNoise);

        knob (ids::oscAFreq,      486.0f, 88.0f, 25.0f);
        knob (ids::oscAPw,        722.0f, 88.0f, 25.0f);
        knob (ids::oscBFreq,      470.0f, 214.0f, 23.0f);
        knob (ids::oscBFine,      546.0f, 214.0f, 23.0f);
        knob (ids::oscBPw,        730.0f, 214.0f, 23.0f);

        knob (ids::mixA,          938.0f, 88.0f, 24.0f);
        knob (ids::mixB,          1024.0f, 88.0f, 24.0f);
        knob (ids::mixNoise,      1110.0f, 88.0f, 24.0f);

        knob (ids::cutoff,        1202.0f, 96.0f, 25.0f);
        knob (ids::resonance,     1288.0f, 96.0f, 25.0f);
        knob (ids::filterEnv,     1372.0f, 96.0f, 23.0f);
        knob (ids::fA,            1198.0f, 214.0f, 23.0f);
        knob (ids::fD,            1282.0f, 214.0f, 23.0f);
        knob (ids::fS,            1366.0f, 214.0f, 23.0f);
        knob (ids::fR,            1450.0f, 214.0f, 23.0f);

        knob (ids::glide,         486.0f, 374.0f, 27.0f);

        knob (ids::masterTune,    1562.0f, 96.0f, 28.0f);
        knob (ids::aA,            1562.0f, 212.0f, 23.0f);
        knob (ids::aD,            1654.0f, 212.0f, 23.0f);
        knob (ids::aS,            1746.0f, 212.0f, 23.0f);
        knob (ids::aR,            1838.0f, 212.0f, 23.0f);
        knob (ids::volume,        1700.0f, 376.0f, 30.0f);

        // ---------- switches ----------
        sw (ids::polyFreqA, 252.0f, 88.0f, 30.0f, 46.0f);
        sw (ids::polyPwA,   318.0f, 88.0f, 30.0f, 46.0f);
        sw (ids::polyFilter,382.0f, 88.0f, 30.0f, 46.0f);

        sw (ids::wheelFreqA, 160.0f, 346.0f, 30.0f, 44.0f);
        sw (ids::wheelFreqB, 212.0f, 346.0f, 30.0f, 44.0f);
        sw (ids::wheelPwA,   264.0f, 346.0f, 30.0f, 44.0f);
        sw (ids::wheelPwB,   316.0f, 346.0f, 30.0f, 44.0f);
        sw (ids::wheelFilter,368.0f, 346.0f, 30.0f, 44.0f);

        sw (ids::oscASync, 834.0f, 88.0f, 30.0f, 46.0f);
        sw (ids::oscBLo,   798.0f, 218.0f, 28.0f, 42.0f);
        sw (ids::oscBKbd,  850.0f, 218.0f, 28.0f, 42.0f);
        sw (ids::filterKbd,1454.0f, 96.0f, 28.0f, 44.0f);
        sw (ids::unison,   618.0f, 368.0f, 32.0f, 46.0f);
        sw (ids::ampRelease, 1558.0f, 366.0f, 30.0f, 44.0f);
        sw (ids::a440,     1648.0f, 92.0f, 30.0f, 44.0f);

        // ---------- shape selectors ----------
        {
            auto* s = new P5ShapeSwitch (proc, P5ShapeSwitch::kLfo);
            s->setBounds (205, 177, 126, 56); add (s); shapeSwitches.push_back (s);
        }
        {
            auto* s = new P5ShapeSwitch (proc, P5ShapeSwitch::kOscA);
            s->setBounds (566, 56, 72, 56); add (s); shapeSwitches.push_back (s);
        }
        {
            auto* s = new P5ShapeSwitch (proc, P5ShapeSwitch::kOscB);
            s->setBounds (576, 180, 108, 56); add (s); shapeSwitches.push_back (s);
        }

        // ---------- cassette / tune momentary switches ----------
        mom ([this] { proc.saveToTape(); showFlash ("CASSETTE SAVED"); refreshAll(); },
             "SAVE TO TAPE: store the current panel settings", 1736.0f, 96.0f, 32.0f, 42.0f);
        mom ([this] {
                 if (proc.loadFromTape()) showFlash ("LOADED FROM TAPE");
                 else showFlash ("NO TAPE DATA");
                 refreshAll();
             }, "LOAD FROM TAPE: recall the stored panel settings", 1838.0f, 96.0f, 32.0f, 42.0f);
        mom ([this] { proc.engine.autoTune(); showFlash ("OSCILLATORS TRIMMED"); refreshAll(); },
             "TUNE: auto-trim oscillator pitch offsets", 1832.0f, 366.0f, 30.0f, 44.0f);

        // ---------- programmer buttons ----------
        {
            auto* b = new P5MomentaryButton ([this] {
                if (proc.isManual()) { proc.loadPatch (proc.getCurrentPatchIndex()); showFlash ("PRESET MODE"); }
                else { proc.setManual (true); selectedBank = proc.getCurrentPatchIndex() / kProgramsPerBank; showFlash ("MANUAL MODE"); }
                refreshAll();
            }, "PRESET", { "PRESET" }, P5MomentaryButton::kDark,
            "PRESET: toggle between stored preset and the manual panel");
            b->setBounds (710, 340, 52, 74); add (b);
        }
        {
            auto* b = new P5MomentaryButton ([this] {
                proc.writePatch(); showFlash ("WRITTEN TO MEMORY");
                refreshAll();
            }, "RECORD", { "RECORD" }, P5MomentaryButton::kOrange,
            "RECORD: write the current panel settings into the selected program");
            b->setBounds (774, 340, 52, 74); add (b);
        }
        {
            auto* b = new P5MomentaryButton ([this] {
                selectedBank = (selectedBank + 1) % kNumBanks;
                showFlash (String::formatted ("BANK %d", selectedBank + 1));
                refreshAll();
            }, "BANK", { "BANK", "SELECT" }, P5MomentaryButton::kLight,
            "BANK SELECT: step through the five program banks");
            b->setBounds (838, 340, 52, 74); add (b);
        }

        display.reset (new P5Display (proc, [this] { return selectedBank; }));
        display->setBounds (906, 348, 80, 46);
        add (display.get());

        for (int i = 0; i < kProgramsPerBank; ++i)
        {
            auto* k = new P5ProgKey (i);
            k->onClick = [this, i] {
                const int idx = selectedBank * kProgramsPerBank + i;
                proc.loadPatch (idx);
                refreshAll();
            };
            k->activeFn = [this, i] {
                return ! proc.isManual() && proc.getCurrentPatchIndex() == selectedBank * kProgramsPerBank + i;
            };
            k->setBounds (1048 + i * 56 - 19, 326, 38, 92);
            add (k);
            progKeys.push_back (k);
        }

        // ---------- wheels ----------
        {
            auto* w = new P5Wheel (proc, true);
            w->setBounds (80, 596, 64, 226); add (w);
            auto* m = new P5Wheel (proc, false);
            m->setBounds (154, 596, 64, 226); add (m);
        }

        // ---------- keyboard ----------
        {
            auto* kb = new P5Keyboard (proc);
            kb->setBounds (252, 554, 1648, 282); add (kb);
        }

        // sync bank to the initially loaded patch
        selectedBank = proc.getCurrentPatchIndex() / kProgramsPerBank;
    }

    void refreshAll()
    {
        for (auto* c : visuals) c->repaint();
        ed.repaint();
    }

    void showFlash (const String& msg)
    {
        flashMsg = msg;
        flashUntil = Time::getMillisecondCounterHiRes() + 1600.0;
        startTimer (1700);
        ed.repaint();
    }

    void paint (Graphics& g)
    {
        g.drawImageAt (bg, 0, 0);

        String txt;
        if (Time::getMillisecondCounterHiRes() < flashUntil && flashMsg.isNotEmpty())
            txt = flashMsg;
        else if (proc.isManual())
            txt = "MANUAL  \xc2\xb7  PANEL EDIT";
        else
        {
            const int idx = proc.getCurrentPatchIndex();
            txt = String (idx + 1).paddedLeft ('0', 2) + "  " + proc.getPatchName (idx).toUpperCase();
            if (proc.isPatchUser (idx)) txt += "   [USER]";
        }

        Font f = silkFont (13.5f, true);
        g.setFont (f);
        g.setColour (Colour (0x991a0e06));
        g.drawText (txt, Rectangle<float> (63.0f, 490.0f, 1100.0f, 32.0f), Justification::centredLeft, false);
        g.setColour (Colour (0xfff2e3c8));
        g.drawText (txt, Rectangle<float> (61.0f, 488.0f, 1100.0f, 32.0f), Justification::centredLeft, false);
    }

    void timerCallback() override
    {
        if (Time::getMillisecondCounterHiRes() >= flashUntil)
        {
            flashMsg.clear();
            stopTimer();
            ed.repaint();
        }
    }
};

Prophet5Editor::Prophet5Editor (Prophet5Processor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setOpaque (true);
    setResizable (false, false);
    setSize (kCanvasW, kCanvasH);
    impl = std::make_unique<Impl> (*this);
}

Prophet5Editor::~Prophet5Editor() = default;

void Prophet5Editor::paint (Graphics& g)
{
    if (impl) impl->paint (g);
}
void Prophet5Editor::resized() {}