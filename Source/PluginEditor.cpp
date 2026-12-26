#include "PluginEditor.h"

#include "NameFont.h"

using namespace engraved;
using namespace engraved::colour;

namespace
{
    constexpr float w = 900.0f, h = 580.0f, railY = 54.0f, cabTop = 72.0f, shelfTop = 526.0f, rule = 366.0f;

    // inside the deck's picture
    constexpr float reelR = 90.0f, reelY = 98.0f, fullPack = 0.90f, thinPack = 0.60f;
    const P supply (116.0f, reelY), takeUp (376.0f, reelY), guideL (172.0f, 206.0f), guideR (320.0f, 206.0f);
    const R heads (204.0f, 184.0f, 84.0f, 38.0f), plate (446.0f, 178.0f, 366.0f, 34.0f);
    const juce::Colour oxide (0xff7a4b3a);
}

void ReelView::tick()
{
    const int sp = (int) proc.apvts.getRawParameterValue ("speed")->load();
    angle += 0.05f * (float) oxyde::speedIps (sp) / 7.5f;
    if (angle > juce::MathConstants<float>::twoPi) angle -= juce::MathConstants<float>::twoPi;
    auto fall = [] (float& shown, float peak) { const float db = juce::Decibels::gainToDecibels (peak, -40.0f); shown += (db - shown) * (db > shown ? 0.4f : 0.08f); };
    fall (inDb, proc.inPeak.exchange (0.0f));
    fall (outDb, proc.outPeak.exchange (0.0f));
    repaint();
}

// the parts of the deck that stand still
void ReelView::drawDeck (juce::Graphics& g)
{
    g.fillAll (steel);
    {
        juce::Random rnd (1935);
        g.setColour (ink.withAlpha (0.10f));
        for (int i = 0; i < 180; ++i)       // brushed metal
        {
            const float x = rnd.nextFloat() * (float) getWidth(), y = rnd.nextFloat() * (float) getHeight();
            cutLine (g, { x, y }, { x + 14.0f + rnd.nextFloat() * 60.0f, y }, 0.9f);
        }
    }
    for (auto c : { supply, takeUp })       // each reel's shadow on the deck
    {
        g.setColour (ink.withAlpha (0.55f));
        g.fillEllipse (disc (c.translated (5.0f, 5.0f), reelR));
    }
}

void ReelView::drawReel (juce::Graphics& g, juce::Point<float> c, float radius, float a, float fill)
{
    // the tape pack, wound in rings
    g.setColour (paper);
    g.fillEllipse (disc (c, radius));
    g.setColour (oxide);
    g.fillEllipse (disc (c, radius * fill));
    g.setColour (ink);
    for (float r = radius * 0.42f; r < radius * fill; r += 4.0f) g.drawEllipse (disc (c, r), 0.9f);
    g.drawEllipse (disc (c, radius * fill), 1.8f);

    // the flange in front of it: a steel plate with three round windows, which turn with the reel
    juce::Path flange;
    flange.setUsingNonZeroWinding (false);
    flange.addEllipse (disc (c, radius));
    constexpr float third = juce::MathConstants<float>::twoPi / 3.0f;
    for (int k = 0; k < 3; ++k) flange.addEllipse (disc (turned (c, a + (float) k * third, radius * 0.585f), radius * 0.285f));
    g.setColour (paper);
    g.fillPath (flange);
    {
        juce::Graphics::ScopedSaveState save (g);
        g.reduceClipRegion (flange);
        g.setColour (ink);
        for (float d = -radius; d < radius; d += 5.0f)      // the light stays where it is as the reel turns
        {
            const float half = std::sqrt (juce::jmax (0.0f, radius * radius - d * d)), low = (d / radius + 1.0f) * 0.5f;
            cutLine (g, { c.x + half * (0.92f - 0.85f * low), c.y + d }, { c.x + half * 1.03f, c.y + d }, 1.0f + 2.2f * low);
        }
    }
    g.setColour (ink);
    for (int k = 0; k < 3; ++k) g.drawEllipse (disc (turned (c, a + (float) k * third, radius * 0.585f), radius * 0.285f), 2.0f);
    g.drawEllipse (disc (c, radius), 2.8f);
    g.drawEllipse (disc (c, radius - 5.0f), 0.9f);

    // the hub, with its three slots
    g.setColour (steel); g.fillEllipse (disc (c, radius * 0.23f));
    g.setColour (ink);   g.drawEllipse (disc (c, radius * 0.23f), 2.2f);
    g.fillEllipse (disc (c, radius * 0.075f));
    for (int k = 0; k < 3; ++k)
    {
        const float t = a + ((float) k + 0.5f) * third;
        g.drawLine ({ turned (c, t, radius * 0.08f), turned (c, t, radius * 0.175f) }, 3.4f);
    }
}

// the tape: off the full reel, round a guide, past the heads, round the other guide and up onto the empty reel
void ReelView::drawTape (juce::Graphics& g)
{
    const P off (supply.x - reelR * fullPack * 0.35f, supply.y + reelR * fullPack * 0.93f), on (takeUp.x + reelR * thinPack * 0.35f, takeUp.y + reelR * thinPack * 0.93f);
    juce::Path tape;
    tape.startNewSubPath (off);
    tape.lineTo (guideL.x - 2.0f, guideL.y + 8.0f);
    tape.lineTo (guideR.x + 2.0f, guideR.y + 8.0f);
    tape.lineTo (on);
    g.setColour (ink);   g.strokePath (tape, juce::PathStrokeType (5.2f, juce::PathStrokeType::curved));
    g.setColour (oxide); g.strokePath (tape, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved));
}

void ReelView::drawVu (juce::Graphics& g, juce::Rectangle<float> r, float db, const juce::String& label)
{
    g.setColour (ink);   g.fillRoundedRectangle (r.expanded (5.0f), 6.0f);
    g.setColour (brass); g.drawRoundedRectangle (r.expanded (2.8f), 4.5f, 1.4f);
    g.setColour (ivory); g.fillRoundedRectangle (r, 3.0f);

    juce::Graphics::ScopedSaveState save (g);
    g.reduceClipRegion (r.toNearestInt());
    const auto pivot = P (r.getCentreX(), r.getBottom() + r.getHeight() * 0.26f);
    const float len = r.getHeight() * 1.10f;
    auto angleFor = [] (float vu) { return -0.48f + 0.96f * juce::jlimit (0.0f, 1.0f, (vu + 20.0f) / 23.0f); };
    juce::Path arc, red;
    arc.addCentredArc (pivot.x, pivot.y, len * 0.80f, len * 0.80f, 0, angleFor (-20), angleFor (0), true);
    red.addCentredArc (pivot.x, pivot.y, len * 0.80f, len * 0.80f, 0, angleFor (0), angleFor (3), true);
    g.setColour (ink); g.strokePath (arc, juce::PathStrokeType (1.6f));
    g.setColour (hot); g.strokePath (red, juce::PathStrokeType (4.0f));
    g.setFont (fonts->labelFont (12.5f));
    for (int d : { -20, -10, -7, -5, -3, -1, 0, 1, 3 })
    {
        const float a = angleFor ((float) d);
        g.setColour (d >= 0 ? hot : ink);
        g.drawLine ({ turned (pivot, a, len * 0.79f), turned (pivot, a, len * 0.87f) }, 1.7f);
        if (d == -20 || d == -10 || d == -5 || d == 0 || d == 3)
            g.drawText (juce::String (std::abs (d)), R (24.0f, 12.0f).withCentre (turned (pivot, a, len * 0.935f)), juce::Justification::centred, false);
    }
    g.setColour (ink);
    g.setFont (fonts->titleFont (15.5f));
    g.drawText (label, R (r.getX() + 9.0f, r.getBottom() - 25.0f, 50.0f, 18.0f), juce::Justification::centredLeft);

    // 0 VU = -18 dBFS
    const float a = angleFor (db + 18.0f);
    g.drawLine ({ pivot, turned (pivot, a, len * 0.86f) }, 2.0f);
    juce::Path boss; boss.addCentredArc (pivot.x, r.getBottom() + 5.0f, 22.0f, 16.0f, 0, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true); boss.closeSubPath();
    g.fillPath (boss);
}

void ReelView::paint (juce::Graphics& g)
{
    deck.paint (g, getWidth(), getHeight(), [this] (juce::Graphics& ig) { drawDeck (ig); });
    drawTape (g);
    drawReel (g, supply, reelR, angle, fullPack);
    drawReel (g, takeUp, reelR, angle * 1.3f, thinPack);
    for (auto c : { guideL, guideR })
    {
        g.setColour (brass); g.fillEllipse (disc (c, 8.0f));
        g.setColour (ink);   g.drawEllipse (disc (c, 8.0f), 2.2f);
        g.fillEllipse (disc (c, 2.4f));
    }
    inked (g, box (heads, 4.0f), wood, 2.6f, 0.45f, 4.0f);

    // the name plate
    const int m = (int) proc.apvts.getRawParameterValue ("machine")->load();
    const int sp = (int) proc.apvts.getRawParameterValue ("speed")->load();
    g.setColour (ink);   g.fillRoundedRectangle (plate, 4.0f);
    g.setColour (brass); g.drawRoundedRectangle (plate.reduced (3.0f), 2.5f, 1.2f);
    g.setColour (ivory);
    g.setFont (fonts->titleFont (19.0f));
    g.drawText (juce::String (oxyde::machineName (m)) + ",  " + oxyde::speedName (sp), plate, juce::Justification::centred, false);

    drawVu (g, { 494.0f, 18.0f, 148.0f, 138.0f }, inDb, "In");
    drawVu (g, { 662.0f, 18.0f, 148.0f, 138.0f }, outDb, "Out");
}

OxydeEditor::OxydeEditor (OxydeProcessor& p)
    : AudioProcessorEditor (&p), processor (p), reels (p)
{
    nameFace = juce::Typeface::createSystemTypefaceFor (nameplate::font, sizeof nameplate::font);
    setLookAndFeel (&look);
    content.setLookAndFeel (&look);     // so the controls have it as they are made
    content.setInterceptsMouseClicks (false, true);
    content.addAndMakeVisible (reels);

    setupKnob (drive,   "drive",   "Drive",     " dB");
    setupKnob (bias,    "bias",    "Bias",      " %");
    setupKnob (bump,    "bump",    "Head Bump", " %");
    setupKnob (wow,     "wow",     "Wow",       " %");
    setupKnob (flutter, "flutter", "Flutter",   " %");
    setupKnob (hiss,    "hiss",    "Hiss",      " %");
    setupKnob (mix,     "mix",     "Mix",       " %");
    setupKnob (output,  "output",  "Output",    " dB");
    bias.s.setTooltip ("Under-biased (left): brighter and grittier.  Over-biased (right): darker, cleaner, more headroom.");

    for (int i = 0; i < oxyde::kNumMachines; ++i) machineBox.addItem (oxyde::machineName (i), i + 1);
    machineBox.setTooltip ("Machine style (each a character, not a copy of any one maker's machine)");
    content.addAndMakeVisible (machineBox);
    machineAtt = std::make_unique<CA> (processor.apvts, "machine", machineBox);

    for (int i = 0; i < oxyde::kNumSpeeds; ++i)
    {
        auto* b = speedBtns.add (new juce::TextButton (oxyde::speedName (i)));
        b->setColour (juce::TextButton::buttonOnColourId, light);
        b->onClick = [this, i]
        {
            if (auto* prm = processor.apvts.getParameter ("speed"))
            {
                prm->beginChangeGesture();
                prm->setValueNotifyingHost (prm->convertTo0to1 ((float) i));
                prm->endChangeGesture();
            }
            syncSpeed();
        };
        content.addAndMakeVisible (b);
    }
    syncSpeed();
    autoGain.setTooltip ("Turns the output down as you drive the tape, so DRIVE changes the sound and not the loudness");
    content.addAndMakeVisible (autoGain);
    autoAtt = std::make_unique<BA> (processor.apvts, "autogain", autoGain);

    {
        juce::StringArray factory;
        for (int i = 0; i < processor.getNumPresets(); ++i) factory.add (processor.getPresetName (i));
        presets = std::make_unique<ufx::PresetBar> (processor, "Oxyde", factory, [this] (int i) { processor.applyPreset (i); syncSpeed(); });
        content.addAndMakeVisible (*presets);
    }

    addAndMakeVisible (content);
    setOpaque (true);
    setResizable (true, true);
    setResizeLimits (baseW * 2 / 3, baseH * 2 / 3, baseW * 2, baseH * 2);
    getConstrainer()->setFixedAspectRatio ((double) baseW / (double) baseH);
    setSize (baseW, baseH);
    startTimerHz (30);
}

OxydeEditor::~OxydeEditor()
{
    stopTimer();
    content.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void OxydeEditor::syncSpeed()
{
    const int s = (int) processor.apvts.getRawParameterValue ("speed")->load();
    for (int i = 0; i < speedBtns.size(); ++i) speedBtns[i]->setToggleState (i == s, juce::dontSendNotification);
}

void OxydeEditor::setupKnob (Knob& k, const juce::String& id, const juce::String& title, const juce::String& suffix)
{
    content.addAndMakeVisible (k.s);      // first, so its value box is made with our colours
    k.s.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    k.s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 20);
    k.s.setTextValueSuffix (suffix);
    k.l.setText (title, juce::dontSendNotification);
    k.l.setJustificationType (juce::Justification::centred);
    k.l.setFont (look.fonts->titleFont (17.0f));
    content.addAndMakeVisible (k.l);
    k.att = std::make_unique<SA> (processor.apvts, id, k.s);
}

void OxydeEditor::drawStill (juce::Graphics& g)
{
    const Room room { w, h, railY, shelfTop };
    drawWall (g, look.theme, room);
    drawShelf (g, *look.fonts, room, "Tape Machine");
    g.setColour (ink);
    g.setFont (juce::Font (juce::FontOptions (nameFace).withHeight (38.0f)));
    g.drawText ("Oxyde", R (22, 5, 220, 44), juce::Justification::centredLeft, false);

    drawCabinet (g, look.theme.cabinet, { 22.0f, cabTop, w - 44.0f, shelfTop - cabTop });
    g.setColour (ink);
    g.fillRect (40.0f, rule, w - 80.0f, 1.0f);
}

void OxydeEditor::paint (juce::Graphics& g)
{
    g.addTransform (content.getTransform());
    scene.paint (g, baseW, baseH, [this] (juce::Graphics& ig) { drawStill (ig); });
}

void OxydeEditor::resized()
{
    content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseW));
    content.setBounds (0, 0, baseW, baseH);

    presets->setBounds (baseW - 20 - 350, 12, 350, 28);
    machineBox.setBounds (baseW - 380 - 190, 12, 190, 28);
    autoGain.setBounds (baseW - 580 - 116, 12, 116, 28);

    reels.setBounds (38, 86, 824, 228);
    auto speeds = juce::Rectangle<int> (40, 326, baseW - 80, 30);
    const int bw = (speeds.getWidth() - 8 * (oxyde::kNumSpeeds - 1)) / oxyde::kNumSpeeds;
    for (auto* b : speedBtns) { b->setBounds (speeds.removeFromLeft (bw)); speeds.removeFromLeft (8); }

    auto r = juce::Rectangle<int> (40, (int) rule + 10, baseW - 80, (int) (shelfTop - rule) - 16);
    const int cw = r.getWidth() / 8;
    for (Knob* k : { &drive, &bias, &bump, &wow, &flutter, &hiss, &mix, &output })
    {
        auto cell = r.removeFromLeft (cw);
        k->l.setBounds (cell.removeFromTop (20));
        k->s.setBounds (cell);
    }
}
