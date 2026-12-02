#include "PluginEditor.h"

using namespace AnmStyle;
using Kind = AnmSegments::Kind;

namespace
{
    constexpr float kRing = 31.0f;                   // the gold range arc's radius

    // Knobs: centre (panel units), label. The order is the order of the value texts.
    constexpr CwKnobSpec kKnobs[CrossWeavePanel::kNumKnobs] = {
        { "osc_note",  "OSC NOTE",   100.0f, 110.0f }, { "osc_tune",  "OSC TUNE",  240.0f, 110.0f },
        { "level1",    "LEVEL 1",    285.0f, 280.0f }, { "level2",    "LEVEL 2",   632.0f, 280.0f },
        { "algorithm", "ALGORITHM",   64.0f, 450.0f }, { "timbre",    "TIMBRE",    158.0f, 450.0f } };

    // Section frames, each with its title set into the top line (at the left, 18 units in).
    struct Frame { float x, y, w, h; const char* title; };
    constexpr Frame kFrames[] = { { 14.5f,  56.5f, 651.0f, 144.0f, "INTERNAL OSCILLATOR" },
                                  { 14.5f, 226.5f, 318.0f, 144.0f, "CARRIER" },
                                  { 347.5f, 226.5f, 318.0f, 144.0f, "MODULATOR" },
                                  { 14.5f, 396.5f, 400.0f, 144.0f, "CROSS-MODULATION" },
                                  { 444.5f, 396.5f, 221.0f, 144.0f, "OUTPUT" } };

    // Row titles (baseline y) and the room each has to the right
    struct RowSpec { const char* text; float x, y, room; };
    constexpr RowSpec kRows[] = { { "PITCH SNAP", 372.0f, 92.0f, 150.0f },
                                  { "SOURCE", 361.0f, 252.0f, 150.0f },
                                  { "MODE", 240.0f, 430.0f, 150.0f } };

    // Grey notes beside a choice (they say what the old menu said): row, x where the note starts, x where its room ends.
    struct NoteSpec { const char* id; int row; const char* text; float x, room; };
    constexpr NoteSpec kNotes[] = { { "carrier", 1, "SINE / SAW", 129.0f, 246.0f }, { "carrier", 2, "TRIANGLE / PULSE", 129.0f, 246.0f },
                                    { "carrier", 3, "SAW / NOISE", 129.0f, 246.0f },
                                    { "input_source", 0, "SIDECHAIN, OR MAIN R", 427.0f, 598.0f },
                                    { "input_source", 2, "R = MODULATOR", 457.0f, 598.0f } };

    const juce::Font& capsFont()  { static const juce::Font f = font (11.0f, false, 2.0f); return f; }
    const juce::Font& knobFont()  { static const juce::Font f = font (11.0f, false, 2.0f); return f; }
    const juce::Font& rowFont()   { static const juce::Font f = font (11.0f, false, 1.5f); return f; }
    const juce::Font& noteFont()  { static const juce::Font f = font (11.0f, false, 1.0f); return f; }
    const juce::Font& listFont()  { static const juce::Font f = font (11.0f, false, 1.2f); return f; }

    // The labels shown for a switch: the parameter's own choices in capitals (checked against the parameter).
    juce::StringArray labelsFor (const juce::String& id)
    {
        if (id == "pitch_snap")   return { "OFF", "STEPS", "SEMITONES" };
        if (id == "follow_midi")  return { "OSC FOLLOWS MIDI" };
        if (id == "carrier")      return { "EXTERNAL", "INTERNAL 1", "INTERNAL 2", "INTERNAL 3" };
        if (id == "input_source") return { "AUTO", "SIDECHAIN", "MAIN L / R" };
        if (id == "mode")         return { "NORMAL", "FREQUENCY SHIFTER" };
        if (id == "output_mode")  return { "MAIN ON BOTH CHANNELS", "MAIN LEFT, AUX RIGHT" };
        jassertfalse;
        return {};
    }

    struct SegSpec { const char* id; Kind kind; juce::Rectangle<int> r; };

    std::vector<SegSpec> segSpecs()
    {
        const int followW = juce::roundToInt (AnmSegments::naturalWidth ("OSC FOLLOWS MIDI", Kind::Option));
        return { { "pitch_snap",   Kind::List,   { 372, 100, 120, 51 } },
                 { "follow_midi",  Kind::Option, { 500, 91, followW, 26 } },
                 { "carrier",      Kind::List,   { 26, 249, 100, 68 } },
                 { "input_source", Kind::List,   { 361, 259, 230, 51 } },
                 { "mode",         Kind::List,   { 240, 433, 170, 34 } },
                 { "output_mode",  Kind::List,   { 459, 433, 195, 34 } } };
    }

    // A path with softly rounded corners through the given points.
    juce::Path run (std::initializer_list<juce::Point<float>> pts)
    {
        juce::Path p;
        std::vector<juce::Point<float>> v (pts);
        p.startNewSubPath (v[0]);
        for (size_t i = 1; i < v.size(); ++i) p.lineTo (v[i]);
        return p.createPathWithRoundedCorners (4.0f);
    }

    void stroke (juce::Graphics& g, const juce::Path& p, bool dotted = false)
    {
        g.setColour (gold());
        if (! dotted)
        {
            g.strokePath (p, juce::PathStrokeType (0.9f));
            return;
        }
        juce::Path d;
        const float dash[2] = { 2.0f, 2.5f };
        juce::PathStrokeType (0.9f).createDashedStroke (d, p, dash, 2);
        g.fillPath (d);
    }

    void node (juce::Graphics& g, float x, float y)
    {
        g.setColour (panel());
        g.fillEllipse (x - 2.6f, y - 2.6f, 5.2f, 5.2f);
        g.setColour (gold());
        g.drawEllipse (x - 2.6f, y - 2.6f, 5.2f, 5.2f, 0.9f);
    }

    const Frame& frameOf (float x, float y)
    {
        for (const auto& f : kFrames)
            if (x >= f.x && x <= f.x + f.w && y >= f.y && y <= f.y + f.h) return f;
        return kFrames[0];
    }

}

const CwKnobSpec& CrossWeavePanel::knobSpec (int i) { return kKnobs[i]; }

// ================================================================================================ panel

CrossWeavePanel::CrossWeavePanel (WarpsAudioProcessor& p) : proc (p)
{
    setLookAndFeel (&lnf);

    // The fixed artwork, drawn once into a stored picture
    backdrop.setBounds (0, 0, panelW, panelH);
    backdrop.setInterceptsMouseClicks (false, false);
    backdrop.setBufferedToImage (true);
    addAndMakeVisible (backdrop);

    // Header: Zoom
    for (int i = 0; i < WarpsAudioProcessor::kNumZooms; ++i)
        zoomMenu.addItem ("ZOOM " + juce::String (juce::roundToInt (WarpsAudioProcessor::kZooms[i] * 100.0f)) + "%", i + 1);
    zoomMenu.setSelectedId (proc.getZoom() + 1, juce::dontSendNotification);
    zoomMenu.setBounds (564, 14, 96, 22);
    zoomMenu.setName ("Zoom");
    zoomMenu.onChange = [this]
    {
        const int z = zoomMenu.getSelectedId() - 1;
        if (z >= 0 && onZoomChosen) onZoomChosen (z);
    };
    addAndMakeVisible (zoomMenu);

    for (int i = 0; i < kNumKnobs; ++i)
    {
        knobs.push_back (std::make_unique<AnmKnob> (proc.apvts, kKnobs[i].id));
        auto& k = *knobs.back();
        k.setBounds (juce::roundToInt (kKnobs[i].x - kRing), juce::roundToInt (kKnobs[i].y - kRing), 62, 62);
        k.setComponentID (kKnobs[i].id);
        k.textFromValueFunction = [this, i] (double v) { return valueTextFor (i, v); };   // also the drag bubble
        addAndMakeVisible (k);
    }

    for (const auto& s : segSpecs())
    {
        auto* prm = dynamic_cast<juce::RangedAudioParameter*> (proc.apvts.getParameter (s.id));
        jassert (prm != nullptr);
        segments.push_back (std::make_unique<AnmSegments> (*prm, labelsFor (s.id), s.kind, 1.2f));
        auto& sg = *segments.back();
        sg.setBounds (s.r);
        sg.setComponentID (s.id);
        addAndMakeVisible (sg);
    }

    updateTexts();
    startTimerHz (30);
}

CrossWeavePanel::~CrossWeavePanel()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

// What each knob's value text says. Readouts show what actually plays: with Pitch Snap on and Osc Follows MIDI on, Osc Tune
// shows its snapped value; with Pitch Snap on and Osc Follows MIDI off, Osc Note shows the snapped note (Osc Note + Osc Tune).
juce::String CrossWeavePanel::valueTextFor (int i, double v) const
{
    auto raw = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load(); };
    const juce::String id (kKnobs[i].id);
    if (std::abs (v) < 0.005) v = 0.0;                    // never show "-0.00"
    const int snap = (int) raw ("pitch_snap");
    const bool follows = raw ("follow_midi") > 0.5f;
    if (id == "osc_tune")
    {
        if (snap == WarpsEngine::SnapOff || ! follows) return juce::String (v, 2);
        const int st = (int) std::lround (WarpsEngine::snapPitch ((float) v, snap));
        return st > 0 ? "+" + juce::String (st) : juce::String (st);
    }
    if (id == "osc_note")
    {
        if (snap == WarpsEngine::SnapOff || follows) return juce::String (v, 2);
        const float total = (float) v + raw ("osc_tune");
        return juce::String ((int) std::lround (WarpsEngine::snapPitch (total, snap)));
    }
    return juce::String (v, 2);
}

juce::Array<juce::Rectangle<int>> CrossWeavePanel::liveAreas()
{
    juce::Array<juce::Rectangle<int>> a;
    for (const auto& k : kKnobs)
        a.add ({ juce::roundToInt (k.x) - 40, juce::roundToInt (k.y) + 55, 80, 17 });   // the value under each knob
    return a;
}

void CrossWeavePanel::updateTexts()
{
    const auto areas = liveAreas();
    for (int i = 0; i < kNumKnobs; ++i)
    {
        const auto s = valueTextFor (i, (double) proc.apvts.getRawParameterValue (kKnobs[i].id)->load());
        if (s != values[(size_t) i])
        {
            values[(size_t) i] = s;
            repaint (areas[i]);
        }
    }
}

void CrossWeavePanel::timerCallback()
{
    updateTexts();
}

std::vector<CwFitItem> CrossWeavePanel::fitItems()
{
    std::vector<CwFitItem> v;
    for (const auto& f : kFrames)
        v.push_back ({ juce::String ("frame title ") + f.title, f.title, capsFont(), f.x + 18.0f, f.x + f.w - 18.0f });
    for (const auto& k : kKnobs)
    {
        const auto& f = frameOf (k.x, k.y);
        v.push_back ({ juce::String ("knob label ") + k.label, k.label, knobFont(), juce::jmax (f.x + 8.0f, k.x - 45.0f), juce::jmin (f.x + f.w - 8.0f, k.x + 45.0f) });
        v.push_back ({ juce::String ("value room ") + k.id, "127.00", font (11.0f), k.x - 40.0f, k.x + 40.0f });
    }
    for (const auto& r : kRows)
        v.push_back ({ juce::String ("row title ") + r.text, r.text, rowFont(), r.x, r.x + r.room });
    for (const auto& s : segSpecs())
    {
        const auto labels = labelsFor (s.id);
        const float x = (float) s.r.getX(), w = (float) s.r.getWidth();
        if (s.kind == Kind::List)
        {
            const auto& f = frameOf (x + 1.0f, (float) s.r.getY() + 1.0f);
            for (const auto& l : labels)
                v.push_back ({ juce::String ("list ") + s.id + ": " + l, l, listFont(), x + 18.0f, juce::jmin (x + w, f.x + f.w - 8.0f) });
        }
        else
            v.push_back ({ juce::String ("option ") + s.id, labels[0], font (AnmDraw::labelSize, false, 1.3f), x + 17.0f, x + w });
    }
    // the grey notes: from the end of their choice's text to the knob's ring
    for (const auto& n : kNotes)
    {
        for (const auto& s : segSpecs())
            if (juce::String (s.id) == n.id)
            {
                v.push_back ({ juce::String ("note ") + n.id + ": " + n.text, n.text, noteFont(), n.x, n.room });
                // and the note starts after its own choice's text
                v.push_back ({ juce::String ("choice before note ") + n.id + ": " + labelsFor (n.id)[n.row], labelsFor (n.id)[n.row], listFont(),
                               (float) s.r.getX() + 18.0f, n.x - 8.0f });
            }
    }
    return v;
}

// ------------------------------------------------------------------------------------------------ fixed artwork

void CrossWeavePanel::paintBackdrop (juce::Graphics& g)
{
    g.setColour (panel());
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 12.0f);

    // Header: the title between two ornament lines
    textIn (g, titleString(), titleFont(), 340.0f, titleBaseline, goldText(), juce::Justification::centred);
    g.setColour (gold());
    g.fillRect (132.0f, 24.6f, ornamentLeftEnd - 132.0f, 0.8f);
    g.fillRect (ornamentRightStart, 24.6f, 548.0f - ornamentRightStart, 0.8f);
    g.fillEllipse (130.2f, 23.2f, 3.6f, 3.6f);
    g.fillEllipse (546.2f, 23.2f, 3.6f, 3.6f);
    textAt (g, "PARTICLEDOTS", 22.0f, 29.0f, muted(), 11.0f, juce::Justification::centredLeft, false, 2.5f);

    // Section frames
    g.setColour (gold());
    for (const auto& f : kFrames)
        g.drawRoundedRectangle (f.x, f.y, f.w, f.h, 10.0f, 0.9f);

    // The flow lines (each one true: see the README). Dotted = only with an internal carrier. Where a line meets a section it
    // ends in a node on the section's frame.
    //  - the oscillator feeds the carrier (only when Carrier is Internal 1-3)
    stroke (g, run ({ { 162.0f, 200.5f }, { 162.0f, 226.5f } }), true);
    //  - the carrier (through Level 1) and the modulator (through Level 2) go into the cross-modulation
    stroke (g, run ({ { 285.0f, 370.5f }, { 285.0f, 383.0f }, { 205.0f, 383.0f }, { 205.0f, 396.5f } }));
    stroke (g, run ({ { 632.0f, 370.5f }, { 632.0f, 389.0f }, { 228.0f, 389.0f }, { 228.0f, 396.5f } }));
    //  - the cross-modulation goes to the output
    stroke (g, run ({ { 414.5f, 450.0f }, { 444.5f, 450.0f } }));
    for (auto pt : { juce::Point<float> (162.0f, 200.5f), { 162.0f, 226.5f }, { 285.0f, 370.5f }, { 205.0f, 396.5f },
                     { 632.0f, 370.5f }, { 228.0f, 396.5f }, { 414.5f, 450.0f }, { 444.5f, 450.0f } })
        node (g, pt.x, pt.y);

    // Frame titles set into the top lines
    for (const auto& f : kFrames)
    {
        const juce::String t (f.title);
        const float tw = widthOf (t, capsFont());
        const float tx = f.x + 18.0f;
        g.setColour (panel());
        g.fillRect (tx - 6.0f, f.y - 5.0f, tw + 12.0f, 10.0f);
        textIn (g, t, capsFont(), tx, f.y + 4.0f, goldText(), juce::Justification::centredLeft);
    }

    // The knobs' range arcs (7:30 round to 4:30) with a dot at each end, and their labels
    for (const auto& k : kKnobs)
    {
        juce::Path arc;
        arc.addCentredArc (k.x, k.y, kRing, kRing, 0.0f, juce::degreesToRadians (-135.0f), juce::degreesToRadians (135.0f), true);
        g.setColour (gold());
        g.strokePath (arc, juce::PathStrokeType (0.9f));
        const float d = kRing * 0.70710678f;
        g.fillEllipse (k.x - d - 1.8f, k.y + d - 1.8f, 3.6f, 3.6f);
        g.fillEllipse (k.x + d - 1.8f, k.y + d - 1.8f, 3.6f, 3.6f);
        textIn (g, k.label, knobFont(), k.x, k.y + 52.0f, text(), juce::Justification::centred);
    }

    // Row titles
    for (const auto& r : kRows)
        textIn (g, r.text, rowFont(), r.x, r.y, goldText(), juce::Justification::centredLeft);

    // The grey notes beside choices: row i of a list sits at y + (i + 0.5) * rowHeight; the text baseline is 4 below its centre
    for (const auto& n : kNotes)
        for (const auto& s : segSpecs())
            if (juce::String (s.id) == n.id)
            {
                const float rowH = (float) s.r.getHeight() / (float) labelsFor (n.id).size();
                const float cy = (float) s.r.getY() + rowH * ((float) n.row + 0.5f);
                textIn (g, n.text, noteFont(), n.x, cy + 4.0f, muted(), juce::Justification::centredLeft);
            }
}

// ------------------------------------------------------------------------------------------------ live drawing

void CrossWeavePanel::paintOverChildren (juce::Graphics& g)
{
    for (int i = 0; i < kNumKnobs; ++i)
        textAt (g, values[(size_t) i], kKnobs[i].x, kKnobs[i].y + 67.0f, muted(), 11.0f);
}

// ================================================================================================ editor

WarpsEditor::WarpsEditor (WarpsAudioProcessor& p) : juce::AudioProcessorEditor (p), proc (p), panel (p)
{
    addAndMakeVisible (panel);
    panel.setBounds (0, 0, panelW, panelH);
    panel.onZoomChosen = [this] (int z) { applyZoom (z); };
    setResizable (false, false);
    applyZoom (proc.getZoom());
}

void WarpsEditor::applyZoom (int z)
{
    proc.setZoom (z);
    panel.getZoomMenu().setSelectedId (proc.getZoom() + 1, juce::dontSendNotification);
    const float s = WarpsAudioProcessor::kZooms[proc.getZoom()];
    setSize (juce::roundToInt ((float) panelW * s), juce::roundToInt ((float) panelH * s));
}

void WarpsEditor::paint (juce::Graphics& g)
{
    g.fillAll (window());
}

void WarpsEditor::resized()
{
    const float s = (float) getWidth() / (float) panelW;
    panel.setTransform (juce::AffineTransform::scale (s));
}
