#include "PluginEditor.h"
#include "BinaryData.h"

namespace
{
    const juce::Colour body   { 0xff1b1a1e }, bodyHi { 0xff2c2a31 }, paper { 0xffe9dfc6 },
                       ink    { 0xff1a1714 }, accent { 0xffd8402a }, silver { 0xffc9ccd1 },
                       tape   { 0xff3b2417 };

    juce::Font titleFont (float h) { return juce::Font (juce::FontOptions ("Impact", h, juce::Font::plain)); }
    juce::Font monoFont  (float h) { return juce::Font (juce::FontOptions ("Courier New", h, juce::Font::bold)); }
}

LowballerEditor::LowballerEditor (LowballerProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    logo = juce::ImageCache::getFromMemory (BinaryData::logo_png, BinaryData::logo_pngSize);
    star = juce::ImageCache::getFromMemory (BinaryData::star_png, BinaryData::star_pngSize);

    auto setup = [this] (Knob& k, juce::Label& l, const juce::String& name, const juce::String& suffix)
    {
        k.setTextValueSuffix (suffix);
        k.setColour (juce::Slider::rotarySliderFillColourId, accent);
        k.setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff555057));
        k.setColour (juce::Slider::thumbColourId, paper);
        k.setColour (juce::Slider::textBoxTextColourId, paper);
        k.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible (k);
        l.setText (name, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setFont (monoFont (12.0f));
        l.setColour (juce::Label::textColourId, silver);
        addAndMakeVisible (l);
    };
    setup (lag, lagL, "LAG", " beat");
    setup (fade, fadeL, "FADE", " ms");
    setup (mix, mixL, "MIX", "");
    setup (length, lengthL, "BARS", "");
    setup (offset, offsetL, "START", "");
    mix.setNumDecimalPlacesToDisplay (2);

    bypass.setColour (juce::ToggleButton::textColourId, silver);
    bypass.setColour (juce::ToggleButton::tickColourId, accent);
    addAndMakeVisible (bypass);

    auto& s = proc.apvts;
    aLag    = std::make_unique<SA> (s, "lag", lag);
    aFade   = std::make_unique<SA> (s, "fade", fade);
    aMix    = std::make_unique<SA> (s, "mix", mix);
    aLength = std::make_unique<SA> (s, "length", length);
    aOffset = std::make_unique<SA> (s, "offset", offset);
    aBypass = std::make_unique<BA> (s, "bypass", bypass);

    setSize (680, 440);
    startTimerHz (30);
}

void LowballerEditor::resized()
{
    auto kb = juce::Rectangle<int> (40, 318, 600, 96);
    const int w = kb.getWidth() / 5;
    Knob* ks[]          = { &lag, &fade, &mix, &length, &offset };
    juce::Label* ls[]   = { &lagL, &fadeL, &mixL, &lengthL, &offsetL };
    for (int i = 0; i < 5; ++i)
    {
        auto c = kb.removeFromLeft (w);
        ls[i]->setBounds (c.removeFromTop (14));
        ks[i]->setBounds (c.reduced (14, 0));
    }
    bypass.setBounds (getWidth() - 110, 12, 96, 22);
}

void LowballerEditor::timerCallback()
{
    if (proc.uiBarPos.load() >= 0.0f) reelAngle += 0.18f;
    repaint();
}

void LowballerEditor::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < LowballerProcessor::maxBars; ++i)
        if (barCells[i].contains (e.getPosition()))
            if (auto* prm = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter ("bar" + juce::String (i + 1))))
            {
                const int next = (prm->getIndex() + (e.mods.isRightButtonDown() ? 2 : 1)) % 3;
                prm->beginChangeGesture();
                prm->setValueNotifyingHost (prm->convertTo0to1 ((float) next));
                prm->endChangeGesture();
            }
}

void LowballerEditor::drawReel (juce::Graphics& g, juce::Point<float> c, float r, float a)
{
    g.setColour (tape);
    g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
    g.setColour (silver);
    g.fillEllipse (c.x - r * 0.55f, c.y - r * 0.55f, r * 1.1f, r * 1.1f);
    g.setColour (ink);
    g.fillEllipse (c.x - r * 0.38f, c.y - r * 0.38f, r * 0.76f, r * 0.76f);
    g.setColour (silver);
    for (int i = 0; i < 6; ++i)
    {
        const float ang = a + i * juce::MathConstants<float>::pi / 3.0f;
        g.fillRect (juce::Rectangle<float> (4, 7).withCentre (c + juce::Point<float> (std::cos (ang), std::sin (ang)) * r * 0.36f));
    }
}

void LowballerEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.fillAll (juce::Colour (0xff0d0c0e));

    // ---- cassette shell
    auto shell = bounds.reduced (10);
    g.setGradientFill (juce::ColourGradient (bodyHi, shell.getX(), shell.getY(), body, shell.getX(), shell.getBottom(), false));
    g.fillRoundedRectangle (shell, 20.0f);
    g.setColour (juce::Colour (0xff4a474f));
    g.drawRoundedRectangle (shell, 20.0f, 2.0f);
    for (auto c : { shell.getTopLeft() + juce::Point<float> (18, 18), shell.getTopRight() + juce::Point<float> (-18, 18),
                    shell.getBottomLeft() + juce::Point<float> (18, -18), shell.getBottomRight() + juce::Point<float> (-18, -18) })
    {
        g.setColour (juce::Colour (0xff75717a)); g.fillEllipse (c.x - 6, c.y - 6, 12, 12);
        g.setColour (ink); g.drawLine (c.x - 4, c.y - 4, c.x + 4, c.y + 4, 1.5f);
    }

    // ---- paper label
    auto label = juce::Rectangle<float> (shell.getX() + 36, shell.getY() + 26, shell.getWidth() - 72, 190);
    g.setColour (paper);
    g.fillRoundedRectangle (label, 8.0f);
    g.setColour (accent);
    g.fillRect (label.getX(), label.getY() + 62, label.getWidth(), 5.0f);
    g.setColour (juce::Colour (0xff2a6fb0));
    g.fillRect (label.getX(), label.getY() + 69, label.getWidth(), 3.0f);

    // title
    g.setColour (ink);
    g.setFont (titleFont (40.0f));
    g.drawText ("Lowballer From Ulaniv", label.withHeight (58).withTrimmedLeft (14).toNearestInt(), juce::Justification::centredLeft);
    g.setFont (monoFont (12.0f));
    g.setColour (juce::Colour (0xff6b6254));
    g.drawText ("by @givenchyshellz", juce::Rectangle<int> ((int) label.getX() + 16, (int) label.getY() + 44, 200, 16), juce::Justification::centredLeft);
    g.drawText ("SIDE A  -  C&S  -  TYPE II", juce::Rectangle<int> ((int) label.getRight() - 230, (int) label.getY() + 44, 218, 16), juce::Justification::centredRight);

    // PNG elements (silver on dark chips so they read on the paper)
    const auto starBox = juce::Rectangle<float> (label.getRight() - 64, label.getY() + 6, 52, 52);
    g.setColour (body); g.fillEllipse (starBox.expanded (2));
    g.drawImage (star, starBox.reduced (6), juce::RectanglePlacement::centred);

    // ---- tape window with reels
    windowArea = juce::Rectangle<float> (label.getX() + 150, label.getY() + 84, label.getWidth() - 300, 92);
    g.setColour (juce::Colour (0xff0f0e10));
    g.fillRoundedRectangle (windowArea, 46.0f);
    g.setColour (juce::Colour (0xff6a666e));
    g.drawRoundedRectangle (windowArea, 46.0f, 2.0f);
    drawReel (g, { windowArea.getX() + 50, windowArea.getCentreY() }, 30.0f, reelAngle);
    drawReel (g, { windowArea.getRight() - 50, windowArea.getCentreY() }, 30.0f, -reelAngle);

    // logo chip on the left of the window
    const auto logoBox = juce::Rectangle<float> (label.getX() + 14, label.getY() + 80, 120, 100);
    g.setColour (body); g.fillRoundedRectangle (logoBox, 6.0f);
    g.drawImage (logo, logoBox.reduced (6), juce::RectanglePlacement::centred);
    const auto starBox2 = juce::Rectangle<float> (label.getRight() - 134, label.getY() + 80, 120, 100);
    g.setColour (body); g.fillRoundedRectangle (starBox2, 6.0f);
    g.drawImage (star, starBox2.reduced (10), juce::RectanglePlacement::centred);

    // ---- bar pattern strip (below label)
    const int length = (int) proc.apvts.getRawParameterValue ("length")->load();
    const int curBar = proc.uiBarIndex.load();
    const float barPos = proc.uiBarPos.load();
    const int cw = 68, gap = 6;
    int x0 = (getWidth() - (8 * cw + 7 * gap)) / 2;
    const int y0 = 238;
    for (int i = 0; i < LowballerProcessor::maxBars; ++i)
    {
        auto r = juce::Rectangle<int> (x0 + i * (cw + gap), y0, cw, 66);
        barCells[i] = r;
        const bool enabled = i < length;
        const int mode = (int) proc.apvts.getRawParameterValue ("bar" + juce::String (i + 1))->load();
        auto rf = r.toFloat();
        g.setColour (enabled ? juce::Colour (0xff111013) : juce::Colour (0xff18171a));
        g.fillRoundedRectangle (rf, 5.0f);

        // mini pattern: lower line = lag section
        const float a = enabled ? 1.0f : 0.3f;
        auto inner = rf.reduced (8, 14);
        const float splitX = inner.getX() + inner.getWidth() * (mode == LowballerProcessor::Second ? 0.75f : 0.25f);
        g.setColour (silver.withAlpha (a));
        if (mode == LowballerProcessor::Off)
            g.drawLine (inner.getX(), inner.getY(), inner.getRight(), inner.getY(), 2.0f);
        else
        {
            g.drawLine (inner.getX(), inner.getY(), splitX, inner.getY(), 2.0f);
            g.setColour (accent.withAlpha (a));
            g.drawLine (splitX, inner.getY(), splitX, inner.getBottom() - 6, 2.0f);
            g.drawLine (splitX, inner.getBottom() - 6, inner.getRight(), inner.getBottom() - 6, 2.0f);
        }
        g.setColour (paper.withAlpha (a));
        g.setFont (monoFont (11.0f));
        g.drawText (juce::String (i + 1) + (mode == 0 ? " off" : mode == 1 ? " 1st" : " 2nd"), r.removeFromBottom (16), juce::Justification::centred);

        if (barPos >= 0.0f && i == curBar && enabled)
        {
            g.setColour (juce::Colours::white.withAlpha (0.9f));
            g.drawRoundedRectangle (rf, 5.0f, 1.5f);
            const float px = rf.getX() + 4 + (rf.getWidth() - 8) * barPos;
            g.fillRect (px, rf.getY() + 4, 2.0f, rf.getHeight() - 8);
        }
    }

    // footer hint
    g.setColour (juce::Colour (0xff77737c));
    g.setFont (monoFont (10.0f));
    g.drawText ("click bar = Off / First / Second   |   right-click = reverse", getLocalBounds().removeFromBottom (24), juce::Justification::centred);
}
