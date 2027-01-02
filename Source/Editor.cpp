#include "Editor.h"
#include <BinaryData.h>
#include <set>

using juce::Graphics; using juce::Colour; using juce::String; using juce::Justification; using Rect = juce::Rectangle<float>;
static constexpr juce::uint32 ON = 0xff0b0508, INK = 0xffffffff, OFF = 0xffffe6ee, GREY = 0xff7a3a52, SOFT = 0xff0b0508, PILL = 0xffffcfdf, STOP = 0xffff2f7d, LINE = 0xffffcfdf, CARD = 0xffffffff, PINK = 0xffff2f7d, PALE = 0xffffa6c6;     // ON is black, INK is what is written on it
static constexpr int W = 1280, H = 740, CX = 1118, CY = 210;
static constexpr float rowOf[numDrums] = { 7, 6, 5, 4, 3, 6, 0, 1, 2, 8 };
struct Tempo { const char* name; int lo, hi; };
static const Tempo tempos[] = { { "Any tempo", 0, 999 }, { "Under 155", 0, 154 }, { "155 to 164", 155, 164 }, { "165 to 174", 165, 174 }, { "175 and up", 175, 999 } };

String dragName (const juce::File& f)
{
   #if JUCE_LINUX                                                       // DAWs here want an address, where a space or a letter like ļ is written as %20 or %C4%BC
    String r ("file://"); const auto path = f.getFullPathName();
    for (auto* c = path.toRawUTF8(); *c != 0; ++c) { const auto b = (juce::uint8) *c; if (b < 128 && (juce::CharacterFunctions::isLetterOrDigit (*c) || String ("/-_.~").containsChar (*c))) r << String::charToString (*c); else r << "%" << String::toHexString ((int) b).paddedLeft ('0', 2).toUpperCase(); }
    return r;
   #else
    return f.getFullPathName();
   #endif
}
juce::Font font (float px, Weight w)
{
    struct Faces { juce::Typeface::Ptr f[2] { juce::Typeface::createSystemTypefaceFor (BinaryData::FredokaMedium_ttf, BinaryData::FredokaMedium_ttfSize),
                                              juce::Typeface::createSystemTypefaceFor (BinaryData::FredokaBold_ttf, BinaryData::FredokaBold_ttfSize) }; };
    static juce::SharedResourcePointer<Faces> faces;
    return juce::Font (juce::FontOptions (faces->f[w == medium ? 0 : 1]).withPointHeight (px));
}
void txt (Graphics& g, const String& s, float x, float y, float w, float lh, float px, Weight wt, juce::uint32 c, Justification j)
{
    g.setColour (Colour (c)); g.setFont (font (px, wt));
    g.drawText (s.toLowerCase(), Rect (x, y, w, lh), j.getOnlyHorizontalFlags() | Justification::verticallyCentred, true);
}
static float widthOf (const String& s, float px, Weight w) { return juce::GlyphArrangement::getStringWidth (font (px, w), s.toLowerCase()); }
static void bordered (Graphics& g, const String& s, float x, float y, float w, float lh, float px, juce::uint32 c, juce::uint32 edge, float thick, Justification j)       // words with a border
{
    juce::GlyphArrangement a; a.addFittedText (font (px, bold), s.toLowerCase(), x, y, w, lh, j.getOnlyHorizontalFlags() | Justification::verticallyCentred, 1, 1.f); juce::Path p; a.createPath (p);
    g.setColour (Colour (edge)); g.strokePath (p, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setColour (Colour (c)); g.fillPath (p);
}
static juce::Path starPath (float x, float y, float r, float turn = 0) { juce::Path p; p.addStar ({ x, y }, 5, r * .46f, r, turn); return p; }
static void star (Graphics& g, float x, float y, float r, juce::uint32 fill, juce::uint32 rim, float thick, float turn = 0)
{
    const auto p = starPath (x, y, r, turn); const auto pen = [] (float t) { return juce::PathStrokeType (t, juce::PathStrokeType::curved, juce::PathStrokeType::rounded); };
    g.setColour (Colour (ON)); g.strokePath (p, pen (thick * 2 + 5)); g.setColour (Colour (rim)); g.strokePath (p, pen (thick * 2)); g.setColour (Colour (fill)); g.strokePath (p, pen (2)); g.fillPath (p);
}
static void target (Graphics& g, float x, float y, float r, bool light, float push)      // rings that jump outwards with the kick
{
    static constexpr float a[6] = { 1, .9f, .72f, .62f, .36f, .2f }, b[6] = { 1, .86f, .7f, .5f, .36f, .16f }; static constexpr juce::uint32 ca[6] = { INK, ON, INK, PINK, INK, ON }, cb[6] = { ON, PINK, ON, INK, PINK, ON };
    for (int i = 0; i < 6; ++i) { const float q = (light ? a : b)[i]; const float z = r * (q + (i == 0 ? .1f : .16f * (1 - q) + .05f) * push); g.setColour (Colour ((light ? ca : cb)[i])); g.fillEllipse (x - z, y - z, z * 2, z * 2); }
}
static void pill (Graphics& g, Rect r, juce::uint32 c, float radius = -1) { g.setColour (Colour (c)); g.fillRoundedRectangle (r, radius < 0 ? r.getHeight() / 2 : radius); }
static void dot (Graphics& g, float x, float y, float r, juce::uint32 c) { g.setColour (Colour (c)); g.fillEllipse (x - r, y - r, r * 2, r * 2); }
static void line (Graphics& g, std::initializer_list<juce::Point<float>> pts, float thick, juce::uint32 c)
{
    juce::Path p; bool first = true; for (auto q : pts) { if (first) p.startNewSubPath (q); else p.lineTo (q); first = false; }
    g.setColour (Colour (c)); g.strokePath (p, juce::PathStrokeType (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}
static void arrow (Graphics& g, Rect r, int dir, float s)           // a round button with an arrow
{
    pill (g, r, PILL); const auto c = r.getCentre(); const float d = (float) dir;
    line (g, { { c.x - s, c.y }, { c.x + s, c.y } }, 1.6f, ON); line (g, { { c.x + d * (s - 3.2f), c.y - 3.2f }, { c.x + d * s, c.y }, { c.x + d * (s - 3.2f), c.y + 3.2f } }, 1.6f, ON);
}
static void padlock (Graphics& g, float x, float y, bool shut)
{
    const auto c = Colour (shut ? ON : 0xffd98aa6); juce::Path p; p.startNewSubPath (4, 7); p.lineTo (4, 4.5f); p.addCentredArc (7, 4.5f, 3, 3, 0, -juce::MathConstants<float>::halfPi, shut ? juce::MathConstants<float>::halfPi : 1.2f);
    if (shut) p.lineTo (10, 7);
    const auto t = juce::AffineTransform::scale (12 / 14.f).translated (x, y);
    juce::Path body; body.addRoundedRectangle (1.5f, 7, 11, 8, 1.5f);
    g.setColour (c); g.strokePath (p, juce::PathStrokeType (1.6f), t); if (shut) g.fillPath (body, t); g.strokePath (body, juce::PathStrokeType (1.6f), t);
}
static String minus (int n) { return n < 0 ? U ("−") + String (-n) : String (n); }
static String signedText (int n) { return (n > 0 ? "+" : "") + minus (n); }

Slide::Slide (juce::RangedAudioParameter& q, const String& label) : param (q), link (q, *this)
{
    setSliderStyle (LinearHorizontal); setTextBoxStyle (NoTextBox, true, 0, 0); setSliderSnapsToMousePosition (false); setScrollWheelEnabled (false);
    setDoubleClickReturnValue (true, q.convertFrom0to1 (q.getDefaultValue())); setTitle (label); setWantsKeyboardFocus (false); setMouseClickGrabsKeyboardFocus (false);
    setMouseCursor (juce::MouseCursor::LeftRightResizeCursor); setTooltip ("Double-click to reset");
}

Look::Look()
{
    setDefaultSansSerifTypeface (font (13, medium).getTypefacePtr());
    setColour (juce::PopupMenu::backgroundColourId, Colour (PILL)); setColour (juce::PopupMenu::textColourId, Colour (ON)); setColour (juce::PopupMenu::highlightedBackgroundColourId, Colour (ON)); setColour (juce::PopupMenu::highlightedTextColourId, Colour (INK));
    setColour (juce::ComboBox::textColourId, Colour (ON)); setColour (juce::TextEditor::textColourId, Colour (ON)); setColour (juce::TextEditor::highlightColourId, Colour (0xffd98aa6)); setColour (juce::CaretComponent::caretColourId, Colour (ON));
}
void Look::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) { pill (g, { 0, 0, (float) w, (float) h }, PILL, 6); const float x = (float) w - 14, y = (float) h / 2; line (g, { { x - 3, y - 1.5f }, { x, y + 1.5f }, { x + 3, y - 1.5f } }, 1.4f, ON); }
void Look::positionComboBoxText (juce::ComboBox& b, juce::Label& l) { l.setBounds (2, 0, b.getWidth() - 22, b.getHeight()); l.setFont (font (12, medium)); }
void Look::fillTextEditorBackground (Graphics& g, int w, int h, juce::TextEditor&) { pill (g, { 0, 0, (float) w, (float) h }, PILL, 8); }
void Look::drawScrollbar (Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool, int start, int size, bool, bool) { juce::ignoreUnused (y, h); pill (g, { (float) x + (float) w - 5, (float) start, 4, (float) size }, 0xffd98aa6); }

//==============================================================================
// One groove block: click to hear, drag to take it into the DAW.
struct Tile : Btn
{
    Tile (KonfekteEditor& ed, int s, int v) : Btn (String (sectionNames[s]) + " " + String (v + 1) + ", click to hear, drag into your DAW", [this] { click(); }), e (ed), section (s), variation (v) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); show(); }
    void show()                                                    // the hits, as they are with the break loop and Chaos
    {
        notes.clear(); const auto b = e.p.made (section, variation); std::set<std::pair<int, int>> seen;
        for (auto& n : b.notes) if (const int slot = slotForNote (n.note); slot >= 0) { const int x = juce::roundToInt ((float) n.tick / (float) b.length * 82); if (seen.insert ({ x, (int) rowOf[slotDrum[slot]] }).second) notes.addWithoutMerging ({ 12 + (float) x / 2, 29 + rowOf[slotDrum[slot]] * 7, 1.3f, 5.8f }); }
        repaint();
    }
    void click()
    {
        if (dragged) return;
        auto& p = e.p;
        if (p.isPlaying() && p.section == section && p.variation == variation) p.stopGroove();
        else { p.section = section; p.variation = variation; p.startGroove(); }
    }
    void mouseDown (const juce::MouseEvent& m) override { dragged = false; Btn::mouseDown (m); }
    void mouseDrag (const juce::MouseEvent& m) override
    {
        Btn::mouseDrag (m);
        if (dragged || m.getDistanceFromDragStart() < 6) return;
        dragged = true; setState (buttonNormal);
        const auto f = e.p.writeBlock (section, variation);
        if (f.existsAsFile()) juce::DragAndDropContainer::performExternalDragDropOfFiles ({ dragName (f) }, false, this);
    }
    void mouseUp (const juce::MouseEvent& m) override { if (! dragged) Btn::mouseUp (m); else setState (buttonNormal); }
    void paintButton (Graphics& g, bool over, bool) override
    {
        const bool on = e.p.section == section && e.p.variation == variation; const auto r = Rect (4, 4, 57, 100);
        pill (g, r.expanded (over || on ? 4.f : 3.f), on ? PINK : INK, 17); pill (g, r, ON, 14); pill (g, r.reduced (4), on || over ? INK : PINK, 10);
        txt (g, String (variation + 1), 12, 9, 40, 18, 15, bold, ON); g.setColour (Colour (ON)); g.fillRectList (notes);
        if (on && e.p.isPlaying()) { g.setColour (Colour (PINK)); g.fillRoundedRectangle (11 + 41 * e.p.progress(), 27, 3, 68, 1.5f); }
    }
    KonfekteEditor& e; int section, variation; bool dragged = false; juce::RectangleList<float> notes;
};

//==============================================================================
class MainView : public juce::Component
{
public:
    explicit MainView (KonfekteEditor& ed) : e (ed), p (ed.p), back (juce::Drawable::createFromImageData (BinaryData::back_svg, BinaryData::back_svgSize)), front (juce::Drawable::createFromImageData (BinaryData::front_svg, BinaryData::front_svgSize))
    {
        setSize (W, H); setOpaque (true);
        {
            const auto way = juce::Drawable::parseSVGPath ("M-30 40C-10 110 40 130 110 130H930C985 130 990 92 1118 92A118 118 0 0 1 1118 328C1010 328 985 290 930 290H112A81 81 0 0 0 112 452H1196C1290 452 1300 624 1190 624H-30"); const float all = way.getLength(); juce::PathFlatteningIterator it (way, {}, .5f); std::vector<juce::Point<float>> raw; if (it.next()) { raw.push_back ({ it.x1, it.y1 }); do raw.push_back ({ it.x2, it.y2 }); while (it.next()); }
            size_t k = 0; float done = 0; for (int i = 0; i < steps; ++i) { const float want = all * (float) i / (steps - 1); while (k + 2 < raw.size() && done + raw[k].getDistanceFrom (raw[k + 1]) < want) { done += raw[k].getDistanceFrom (raw[k + 1]); ++k; } const float d = juce::jmax (.001f, raw[k].getDistanceFrom (raw[k + 1])); track[(size_t) i] = raw[k] + (raw[k + 1] - raw[k]) * juce::jlimit (0.f, 1.f, (want - done) / d); }
        }
        { juce::Random r (5); float x = 0; while (x < W) { const float w = 14.f + (float) r.nextInt (4) * 7; city.push_back ({ x, w, 8.f + (float) r.nextInt (46), r.nextInt (numDrums), r.nextInt (5) == 0 }); x += w; } }

        for (int side = 0; side < 2; ++side)
        {
            const int x = 396 + side * 260;
            for (int dir : { -1, 1 }) add (String (dir < 0 ? "Previous " : "Next ") + (side ? "groove" : "drum kit"), [this, side, dir] { if (side) e.stepGroove (dir); else p.step (dir); }, dir < 0 ? x + 7 : x + 207, 17, 32, 32)->draw = [dir] (Graphics& g, Btn& b) { dot (g, 16, 16, 16, b.isOver() ? PINK : ON); chevron (g, 16, 16, dir, 5, INK); };
        }
        add ("Browse drum kits", [this] { e.open (Panel::kits); }, 438, 12, 162, 42)->draw = [this] (Graphics& g, Btn&) { const int kept = p.kept(); twoLines (g, p.title(), p.current == "mix" ? "changed, click to save" : kept ? String (kept) + (kept > 1 ? " drums kept" : " drum kept") : p.current[0] == 'm' ? String ("your drum kit") : String ("drum kit")); };
        add ("Browse all grooves", [this] { e.open (Panel::grooves); }, 698, 12, 162, 42)->draw = [this] (Graphics& g, Btn&) { twoLines (g, family().name, "groove, " + String (family().bpm) + " bpm" + (e.query.isNotEmpty() || e.style >= 0 || e.tempo ? ", filtered" : "")); };
        add ("Settings", [this] { e.open (Panel::settings); }, 1040, 10, 96, 46)->draw = [] (Graphics& g, Btn& b) { frame (g, b, b.isOver() ? PINK : ON, INK); txt (g, "Settings", 0, 0, 96, 46, 16, bold, INK, Justification::centred); };
        add ("How it works", [this] { e.open (Panel::help); }, 986, 10, 46, 46)->draw = [] (Graphics& g, Btn& b) { frame (g, b, b.isOver() ? PINK : ON, INK); txt (g, "?", 0, 0, 46, 46, 24, bold, INK, Justification::centred); };
        news = add ("Download the new version", [this] { e.updates.openPage(); }, 1066, 685, 110, 42); news->draw = [] (Graphics& g, Btn& b) { frame (g, b, b.isOver() ? PALE : PINK, INK); txt (g, "Download", 0, 0, 110, 42, 15, bold, b.isOver() ? ON : INK, Justification::centred); };
        skip = add ("Skip this version", [this] { e.updates.dismiss(); }, 1184, 685, 70, 42); skip->draw = [] (Graphics& g, Btn& b) { frame (g, b, b.isOver() ? PINK : ON, INK); txt (g, "Skip", 0, 0, 70, 42, 15, bold, INK, Justification::centred); };
        showNews();
        add ("Play or stop", [this] { p.isPlaying() ? p.stopGroove() : p.startGroove(); }, 1146, 10, 108, 46)->draw = [this] (Graphics& g, Btn& b) { const bool on = p.isPlaying(); frame (g, b, on ? PINK : b.isOver() ? PALE : INK, ON); txt (g, on ? "Stop" : "Play", 0, 0, 108, 46, 21, bold, on ? INK : ON, Justification::centred); };

        for (int d = 0; d < numDrums; ++d) addDrum (d);
        for (int i = 0; i < numFx; ++i) addFx (i);
        dial = std::make_unique<Slide> (*p.chaos, "Chaos, adds rolls, stutters and extra hits"); dial->setTooltip ("Drag up for more rolls, stutters and extra hits. Double-click to reset");
        dial->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); dial->setMouseDragSensitivity (200); dial->setMouseCursor (juce::MouseCursor::UpDownResizeCursor); dial->setBounds (CX - 80, CY - 80, 160, 160);
        dial->draw = [this] (Graphics& g, Slide& s)
        {
            const float v = s.part(), shake = e.p.isPlaying() ? v * v * 5 * energy[kick] : 0; g.addTransform (juce::AffineTransform::translation (shake * std::sin (clock * 61), shake * std::cos (clock * 47)));
            dot (g, 80, 80, 70, ON); g.setColour (Colour (0xff4a1c30)); g.drawEllipse (20, 20, 120, 120, 11);
            if (v > .002f) { juce::Path a; a.addCentredArc (80, 80, 60, 60, 0, 0, v * juce::MathConstants<float>::twoPi, true); g.setColour (Colour (INK)); g.strokePath (a, juce::PathStrokeType (11, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
            bordered (g, "Chaos", 20, 40, 120, 30, 25, PINK, INK, 5, Justification::centred); txt (g, String (juce::roundToInt (v * 100)), 20, 70, 120, 46, 44, bold, INK, Justification::centred);
        };
        addAndMakeVisible (*dial);
        for (int dir : { -1, 1 }) add (String (dir < 0 ? "Previous" : "Next") + " break loop", [this, dir] { p.set (p.loop, (float) ((p.loop->getIndex() + dir + numLoops) % numLoops)); }, dir < 0 ? 1032 : 1174, 370, 34, 32)->draw = [dir] (Graphics& g, Btn& b) { chevron (g, 17, 16, dir, 4.5f, b.isOver() ? PINK : ON); };
        const auto big = [this] (const String& n, const String& tip, int x, float& spin, std::function<void()> f) { auto* b = add (n, [&spin, f] { spin = 1; f(); }, x - 46, 406, 92, 84); b->setTooltip (tip); b->draw = [&spin] (Graphics& g, Btn& t) { star (g, 46, 46, t.isOver() ? 34.f : 31.f, t.isOver() ? INK : PINK, t.isOver() ? PINK : INK, 5, spin * juce::MathConstants<float>::twoPi * .4f); }; return b; };
        diceStar = big ("Dice", "A random kit for every drum that is not locked", 1090, diceSpin, [this] { p.dice(); });
        chaosStar = big ("New chaos", "Other extra hits, as many as before", 1194, chaosSpin, [this] { p.newChaos(); });
        for (int d = 0; d < numDrums; ++d) hits[d] = p.hitCount (d);
        refresh();
    }

    void showNews() { const auto v = e.updates.notice(); newer = v.isEmpty() ? String() : "Konfekte " + v + " is out"; for (auto* b : { news, skip }) b->setVisible (newer.isNotEmpty()); repaint (600, 680, 680, 60); }
    void refresh()
    {
        if (p.family != shownFamily)
        {
            shownFamily = p.family; tiles.clear(); static const int most[6] = { 2, 4, 4, 4, 2, 2 }; int x = 37;
            for (int s = 0; s < 6; ++s)
            {
                partX[s] = (float) x;
                for (int v = 0; v < juce::jmin (most[s], (int) family().parts[(size_t) s].size()); ++v) { tiles.push_back (std::make_unique<Tile> (e, s, v)); addAndMakeVisible (*tiles.back()); tiles.back()->setBounds (x - 4, 568, 65, 108); x += 64; }
                x += 14;
            }
        }
        else if (p.loop->getIndex() != shownLoop || p.chaosSeed != shownSeed || std::abs (p.get (p.chaos) - shownChaos) > 1e-4f) for (auto& t : tiles) t->show();
        shownLoop = p.loop->getIndex(); shownSeed = p.chaosSeed; shownChaos = p.get (p.chaos);
        repaint();
    }
    // Everything that moves: called on every frame, and repaints only what changed.
    void tick()
    {
        const auto t = KonfekteEditor::pretendTime >= 0 ? KonfekteEditor::pretendTime : juce::Time::getMillisecondCounterHiRes() * .001; const float dt = (float) juce::jlimit (0., .1, t - lastTime); lastTime = t;
        const bool playing = p.isPlaying(), moves = p.library->settings.getBoolValue ("moves", true);
        const float fade = std::exp (-dt * 9);
        for (int d = 0; d < numDrums; ++d)
        {
            const int h = p.hitCount (d); const float was = energy[d];
            energy[d] = h != hits[d] ? 1.f : energy[d] < .01f ? 0.f : energy[d] * fade; hits[d] = h;
            if (energy[d] != was) stars[(size_t) d]->repaint();
        }
        if (playing) for (auto& tl : tiles) if (tl->section == p.section && tl->variation == p.variation) tl->repaint();
        if (playing != wasPlaying) { wasPlaying = playing; repaint(); }
        if (! moves) { if (comet >= 0) { comet = -1; repaint(); } return; }
        clock += dt;
        for (auto* s : { &diceSpin, &chaosSpin }) if (*s > 0) { *s = juce::jmax (0.f, *s - dt * 2.2f); (s == &diceSpin ? diceStar : chaosStar)->repaint(); }
        for (int i = 0; i < numTargets; ++i) { const float v = energy[targets[i].drum], was = shownPush[i]; if (std::abs (v - was) > .004f) { shownPush[i] = v; const float r = targets[i].r * 1.12f + 2; repaint (Rect (targets[i].x - r, targets[i].y - r, r * 2, r * 2).toNearestIntEdges()); } }
        if (playing && p.get (p.chaos) > .02f && energy[kick] > 0) dial->repaint();
        bool cityMoved = false; for (int d = 0; d < numDrums; ++d) { if (std::abs (energy[d] - cityAt[d]) > .02f) { cityAt[d] = energy[d]; cityMoved = true; } } if (cityMoved) repaint (0, 440, W, 92);
        if (energy[snare] > 0 || energy[clap] > 0 || logoMoved) { logoMoved = energy[snare] + energy[clap] > 0; repaint (0, 0, 300, 76); }
        // the comet on the line goes with the block, or strolls when nothing plays
        const auto old = cometBox; const float to = playing ? p.progress() : std::fmod (juce::jmax (0.f, comet) + dt / 14, 1.f); comet = to; cometBox = {};
        for (int i = 0; i <= tail; i += 4) { const auto q = track[(size_t) juce::jlimit (0, steps - 1, (int) (comet * (steps - 1)) - i)]; const auto r = juce::Rectangle<int> ((int) q.x - 24, (int) q.y - 24, 48, 48); if (i % 24 == 0) { repaint (r); cometBox.add (r); } }
        for (auto& r : old) repaint (r);
        twinkle += dt; if (twinkle > .08f) { twinkle = 0; repaint (902, 160, 118, 96); }
    }

    void paint (Graphics& g) override
    {
        const float s = g.getInternalContext().getPhysicalPixelScaleFactor(); const int w = juce::jlimit (W / 2, W * 4, juce::roundToInt ((float) W * s));
        if (under.getWidth() != w)                                                                            // the still parts are drawn once for each window size
        {
            const float z = (float) w / W; const int h = juce::roundToInt ((float) H * z);
            under = juce::Image (juce::Image::RGB, w, h, true); { Graphics q (under); q.addTransform (juce::AffineTransform::scale (z)); if (back) back->draw (q, 1); }
            over = juce::Image (juce::Image::ARGB, w, h, true); Graphics q (over); q.addTransform (juce::AffineTransform::scale (z)); if (front) front->draw (q, 1);
            for (int d = 0; d < numDrums; ++d) bordered (q, drumName (d), cellX (d) - 85, cellY (d) + 28, 170, 26, 20, INK, ON, 6, Justification::centred);
            for (int i = 0; i < numFx; ++i) bordered (q, fxParams[i].name, 92.f + 116.f * (float) i, 487, 116, 24, 18, INK, ON, 6, Justification::centred);
            bordered (q, "Dice", 1030, 487, 120, 24, 18, INK, ON, 6, Justification::centred); bordered (q, "New chaos", 1134, 487, 120, 24, 18, INK, ON, 6, Justification::centred); bordered (q, "Break loop", 1000, 346, 240, 22, 16, INK, ON, 5, Justification::centred);
            for (int x : { 396, 656 }) { pill (q, Rect ((float) x, 10, 246, 46), ON); pill (q, Rect ((float) x, 10, 246, 46).reduced (4), INK); }
            pill (q, { 1030, 370, 180, 32 }, ON); pill (q, { 1033, 373, 174, 26 }, INK);
            txt (q, "Click a block to hear it. Drag it onto a track to use it.", 34, 694, 800, 24, 15, medium, PALE);
        }
        const auto all = getLocalBounds().toFloat(); g.drawImage (under, all);
        juce::Path skyline; for (auto& b : city) { const float top = 530 - b.h - 26 * cityAt[b.drum]; skyline.addRectangle (b.x, top, b.w + .5f, 534 - top); if (b.mast) skyline.addRectangle (b.x + b.w / 2 - 1, top - 14, 2, 15); }
        g.setColour (Colour (ON)); g.fillPath (skyline);
        for (int i = 0; i < numTargets; ++i) target (g, targets[i].x, targets[i].y, targets[i].r, targets[i].light, shownPush[i]);
        g.drawImage (over, all);
        if (comet >= 0)
        {
            const int at = (int) (comet * (steps - 1)); juce::Path trail; bool first = true;
            for (int i = tail; i >= 0; --i) { if (at - i < 0) continue; const auto q = track[(size_t) (at - i)]; if (first) trail.startNewSubPath (q); else trail.lineTo (q); first = false; }
            g.setColour (Colour (PINK)); g.strokePath (trail, juce::PathStrokeType (6, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            const auto q = track[(size_t) at]; star (g, q.x, q.y, 11, INK, PINK, 3, clock * 5);
        }
        star (g, 960, 214, 30, ON, INK, 5, .17f + .12f * std::sin (clock * 1.7f)); star (g, 996, 176, 17 + 1.5f * std::sin (clock * 2.3f), PINK, INK, 4, -.17f - .2f * std::sin (clock * 1.3f)); star (g, 925, 180, 13 + 1.5f * std::sin (clock * 3.1f), INK, ON, 2, .35f + .2f * std::sin (clock * 1.9f));
        if (g.getClipBounds().intersects (juce::Rectangle<int> (0, 0, 300, 76)))                                                 // the name hops on the snare, one letter after another
        {
            juce::GlyphArrangement a; a.addLineOfText (font (58, bold), "konfekte", 24, 52); const float hop = juce::jmax (energy[snare], energy[clap]); juce::Path name;
            for (int i = 0; i < a.getNumGlyphs(); ++i) { juce::Path l; a.getGlyph (i).createPath (l); l.applyTransform (juce::AffineTransform::translation (0, -9 * hop * std::abs (std::sin (hop * 3 + (float) i * .8f)))); name.addPath (l); }
            g.setColour (Colour (ON)); g.strokePath (name, juce::PathStrokeType (11, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); g.setColour (Colour (INK)); g.fillPath (name);
        }
        if (newer.isNotEmpty()) txt (g, newer, 700, 694, 352, 24, 16, bold, INK, Justification::right);
        for (int i = 0; i < 6; ++i) txt (g, sectionNames[i], partX[i] - 2, 539, 130, 26, 20, bold, INK);
        txt (g, p.loop->getCurrentChoiceName(), 1062, 371, 116, 30, 15, bold, ON, Justification::centred);
    }

private:
    Btn *news = nullptr, *skip = nullptr; String newer;                 // the notice about a new version
    static constexpr int steps = 1600, tail = 90, numTargets = 7;
    struct Target { float x, y, r; bool light; int drum; };
    static constexpr Target targets[numTargets] = { { 322, 24, 62, true, kick }, { 420, -6, 40, false, hat }, { 942, 6, 34, false, snare }, { 1256, 120, 44, true, perc }, { 1262, 250, 30, false, openHat }, { 16, 212, 46, true, clap }, { CX, CY, 106, false, kick } };
    struct House { float x, w, h; int drum; bool mast; };
    static float cellX (int d) { return 150.f + 172.f * (float) (d % 5); }
    static float cellY (int d) { return d < 5 ? 130.f : 290.f; }
    const Family& family() const { return p.library->families[(size_t) p.family]; }
    Btn* add (const String& name, std::function<void()> f, int x, int y, int w, int h) { buttons.push_back (std::make_unique<Btn> (name, std::move (f))); auto* b = buttons.back().get(); b->setBounds (x, y, w, h); addAndMakeVisible (b); return b; }
    static void frame (Graphics& g, Btn& b, juce::uint32 fill, juce::uint32 rim) { const auto r = b.getLocalBounds().toFloat(); pill (g, r, rim); pill (g, r.reduced (4), fill); }
    static void chevron (Graphics& g, float x, float y, int dir, float s, juce::uint32 c) { const float d = (float) dir * s * .55f; line (g, { { x - d, y - s }, { x + d, y }, { x - d, y + s } }, 3.2f, c); }
    static void twoLines (Graphics& g, const String& a, const String& b) { txt (g, a, 0, 2, 162, 20, 18, bold, ON, Justification::centred); txt (g, b, 0, 21, 162, 16, 13, medium, ON, Justification::centred); }
    void addDrum (int d)
    {
        const int x = (int) cellX (d), y = (int) cellY (d); const auto name = drumName (d);
        auto* s = add (name + ", click for pitch, length and more", [this, d] { if (! p.isPlaying()) p.tap (d); e.open (Panel::drum, d); }, x - 46, y - 46, 92, 92); stars.push_back (s);
        s->draw = [this, d] (Graphics& g, Btn& b) { const float v = energy[d]; star (g, 46, 46, (b.isOver() ? 28.f : 25.f) + 9 * v, v > .25f ? PINK : ON, INK, 5, (d % 2 ? -.5f : .5f) * v); };
        const auto r = juce::Rectangle<int> (x - 76, y + 56, 124, 28);
        add (name + ", choose its kit", [this, d, r]
        {
            juce::PopupMenu m; m.setLookAndFeel (&getLookAndFeel()); for (int k = 0; k < numKits; ++k) m.addItem (k + 1, kitName (k).toLowerCase(), true, p.kit[(size_t) d]->getIndex() == k);
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (r)).withParentComponent (this), [safe = SafePointer<MainView> (this), d] (int k) { if (safe && k > 0) safe->p.setKit (d, k - 1); });
        }, r.getX(), r.getY(), 124, 28)->draw = [this, d] (Graphics& g, Btn& b) { pill (g, { 0, 0, 124, 28 }, ON); pill (g, { 3, 3, 118, 22 }, b.isOver() ? OFF : INK); txt (g, p.kit[(size_t) d]->getCurrentChoiceName(), 24, 1, 76, 26, 14, bold, ON, Justification::centred); };
        for (int dir : { -1, 1 }) add (name + (dir < 0 ? ", previous kit" : ", next kit"), [this, d, dir] { p.setKit (d, p.kit[(size_t) d]->getIndex() + dir); }, dir < 0 ? x - 75 : x + 21, y + 57, 26, 26)->draw = [dir] (Graphics& g, Btn& b) { chevron (g, 13, 13, dir, 4.2f, b.isOver() ? PINK : ON); };
        add ("Lock " + name + ", keep it when the kit changes", [this, d] { p.locked[(size_t) d] = ! p.locked[(size_t) d]; ++p.version; }, x + 52, y + 56, 28, 28)->draw = [this, d] (Graphics& g, Btn& b)
        {
            const bool on = p.locked[(size_t) d]; dot (g, 14, 14, 14, ON); if (! on) dot (g, 14, 14, 11, b.isOver() ? INK : PALE); const auto c = Colour (on ? INK : ON);
            juce::Path a; a.startNewSubPath (10.6f, 14); a.lineTo (10.6f, 11.4f); a.addCentredArc (14, 11.4f, 3.4f, 3.4f, 0, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi); if (on) a.lineTo (17.4f, 14);
            g.setColour (c); g.strokePath (a, juce::PathStrokeType (2.2f)); g.fillRoundedRectangle (8.5f, 13.5f, 11, 8, 2);
        };
        auto v = std::make_unique<Slide> (*p.dp[(size_t) d][dVol], name + " volume"); v->setBounds (x - 84, y + 85, 172, 22);
        v->draw = [] (Graphics& g, Slide& q) { pill (g, { 8, 6, 156, 10 }, ON); const float w = 148 * q.part(); pill (g, { 11, 9, juce::jmax (4.f, w), 4 }, INK); dot (g, 10 + w, 11, 9, ON); dot (g, 10 + w, 11, 5, INK); };
        v->released = [this, d] { if (! p.isPlaying()) p.tap (d); }; addAndMakeVisible (*v); slides.push_back (std::move (v));
    }
    void addFx (int i)
    {
        auto s = std::make_unique<Slide> (*p.fx[(size_t) i], String (fxParams[i].name) + ", " + fxParams[i].what); s->setBounds (117 + 116 * i, 419, 66, 66);
        s->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag); s->setMouseDragSensitivity (160); s->setMouseCursor (juce::MouseCursor::UpDownResizeCursor); s->setTooltip (String (fxParams[i].name) + ": " + fxParams[i].what + ". Double-click to reset");
        s->draw = [] (Graphics& g, Slide& v)
        {
            const float a = (-135 + 270 * v.part()) * juce::MathConstants<float>::pi / 180; g.setColour (Colour (PINK));
            if (v.part() > .002f) { juce::Path arc; arc.addCentredArc (33, 33, 24.5f, 24.5f, 0, -135 * juce::MathConstants<float>::pi / 180, a, true); g.strokePath (arc, juce::PathStrokeType (7, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
            dot (g, 33 + std::sin (a) * 24.5f, 33 - std::cos (a) * 24.5f, 5.5f, ON); txt (g, String (juce::roundToInt (v.part() * 100)), 13, 23, 40, 20, 15, bold, INK, Justification::centred);
        };
        s->moved = [this] { p.touched(); }; addAndMakeVisible (*s); slides.push_back (std::move (s));
    }
    KonfekteEditor& e; KonfekteProcessor& p; std::unique_ptr<juce::Drawable> back, front; juce::Image under, over;
    std::array<juce::Point<float>, steps> track; std::vector<House> city;
    std::vector<std::unique_ptr<Btn>> buttons; std::vector<Btn*> stars; std::vector<std::unique_ptr<Slide>> slides; std::vector<std::unique_ptr<Tile>> tiles; std::unique_ptr<Slide> dial; Btn *diceStar = nullptr, *chaosStar = nullptr;
    int shownFamily = -1, shownLoop = 0, shownSeed = 1; float shownChaos = 0, partX[6] {}; int hits[numDrums] {}; bool wasPlaying = false, logoMoved = false;
    double lastTime = juce::Time::getMillisecondCounterHiRes() * .001; float energy[numDrums] {}, cityAt[numDrums] {}, shownPush[numTargets] {}, clock = 0, comet = 0, twinkle = 0, diceSpin = 0, chaosSpin = 0; juce::RectangleList<int> cometBox;
};

//==============================================================================
// The windows that open over the frosted plugin.
class Window : public juce::Component
{
public:
    Window (KonfekteEditor& ed, Panel kind, int dr) : e (ed), p (ed.p), panel (kind), drum (dr)
    {
        setSize (W, H); setOpaque (true); setWantsKeyboardFocus (true); addAndMakeVisible (card);
        if (panel == Panel::drum) buildDrum(); else if (panel == Panel::kits) buildKits(); else if (panel == Panel::grooves) buildGrooves(); else if (panel == Panel::help) buildHelp(); else buildSettings();
        auto* x = add ("Close", [this] { e.close(); }, card.getWidth() - 46, 14, 32, 32); x->draw = [] (Graphics& g, Btn&) { pill (g, { 0, 0, 32, 32 }, PILL); line (g, { { 11.5f, 11.5f }, { 20.5f, 20.5f } }, 1.8f, ON); line (g, { { 20.5f, 11.5f }, { 11.5f, 20.5f } }, 1.8f, ON); };
        frost();
    }
    void frost()                                                   // a blurred picture of the plugin behind the window
    {
        auto im = e.view().createComponentSnapshot (e.view().getLocalBounds(), true, .5f).convertedToFormat (juce::Image::RGB); const int w = im.getWidth(), h = im.getHeight();
        {
            juce::Image::BitmapData b (im, juce::Image::BitmapData::readWrite); std::vector<juce::uint8> buf ((size_t) juce::jmax (w, h));
            const auto pass = [&] (juce::uint8* s, int step, int n) { constexpr int R = 3; for (int i = 0; i < n; ++i) buf[(size_t) i] = s[i * step]; int sum = 0; for (int i = -R; i <= R; ++i) sum += buf[(size_t) juce::jlimit (0, n - 1, i)]; for (int i = 0; i < n; ++i) { s[i * step] = (juce::uint8) (sum / (2 * R + 1)); sum += buf[(size_t) juce::jmin (n - 1, i + R + 1)] - buf[(size_t) juce::jmax (0, i - R)]; } };
            for (int k = 0; k < 2; ++k) for (int c = 0; c < 3; ++c) { for (int y = 0; y < h; ++y) pass (b.getLinePointer (y) + c, b.pixelStride, w); for (int x = 0; x < w; ++x) pass (b.getLinePointer (0) + x * b.pixelStride + c, b.lineStride, h); }
        }
        behind = im; repaint();
    }
    void refresh() { frost(); if (update) update(); }
    void paint (Graphics& g) override { g.drawImage (behind, getLocalBounds().toFloat()); g.fillAll (Colour (0x80200510)); const auto c = card.getBounds().toFloat(); pill (g, c.expanded (9), INK, 33); pill (g, c.expanded (5), ON, 29); pill (g, c, CARD, 24); }
    void mouseDown (const juce::MouseEvent& m) override { if (! card.getBounds().contains (m.getPosition())) e.close(); }
    bool keyPressed (const juce::KeyPress& k) override { if (k == juce::KeyPress::escapeKey) { e.close(); return true; } return false; }
    KonfekteEditor& e; KonfekteProcessor& p; const Panel panel; const int drum;

private:
    struct Card : juce::Component { std::function<void (Graphics&)> draw; void paint (Graphics& g) override { if (draw) draw (g); } } card;
    void size (int w, int h) { card.setBounds ((W - w) / 2, (H - h) / 2, w, h); }
    Btn* add (const String& n, std::function<void()> f, int x, int y, int w, int h, juce::Component* in = nullptr) { buttons.push_back (std::make_unique<Btn> (n, std::move (f))); auto* b = buttons.back().get(); b->setBounds (x, y, w, h); (in ? in : &card)->addAndMakeVisible (b); return b; }
    // a rounded button whose colours follow whether it is chosen
    Btn* chip (const String& n, std::function<bool()> on, std::function<void()> f, int x, int y, int w, int h, float px, float radius, bool centre = true, juce::Component* in = nullptr)
    {
        auto* b = add (n, std::move (f), x, y, w, h, in); b->draw = [n, on, px, radius, centre] (Graphics& g, Btn& t) { const bool o = on(); pill (g, t.getLocalBounds().toFloat(), o ? ON : OFF, radius); txt (g, n, centre ? 0.f : 11.f, 0, (float) t.getWidth() - (centre ? 0 : 11), (float) t.getHeight(), px, semi, o ? INK : SOFT, centre ? Justification::centred : Justification::left); };
        return b;
    }
    Btn* solid (const String& n, std::function<void()> f, int x, int y, int w, juce::uint32 bg, juce::uint32 fg) { auto* b = add (n, std::move (f), x, y, w, 30); b->draw = [n, bg, fg] (Graphics& g, Btn& t) { pill (g, t.getLocalBounds().toFloat(), bg); txt (g, n, 0, 0, (float) t.getWidth(), 30, 12.5f, semi, fg, Justification::centred); }; return b; }
    static void toggle (Graphics& g, float x, float y, bool on) { pill (g, { x, y, 34, 18 }, on ? ON : 0xffd98aa6); dot (g, x + (on ? 25 : 9), y + 9, 6, INK); }
    void repaintAll() { card.repaint(); }

    void buildDrum()
    {
        size (700, 408); const int d = drum;
        for (int o = 0; o < numDrums; ++o) { const int i = o; add (drumName (o), [this, o] { if (! p.isPlaying()) p.tap (o); e.open (Panel::drum, o); }, 26 + i * 32, 17, 26, 26)->draw = [o, d] (Graphics& g, Btn&) { pill (g, { 0, 0, 26, 26 }, o == d ? ON : PILL); txt (g, String (o + 1), 0, 0, 26, 26, 12, bold, o == d ? INK : ON, Justification::centred); }; }
        for (int dir : { -1, 1 }) add (String (dir < 0 ? "Previous " : "Next ") + drumName (d), [this, d, dir] { p.setKit (d, p.kit[(size_t) d]->getIndex() + dir); }, dir < 0 ? 180 : 486, 62, 34, 34)->draw = [dir] (Graphics& g, Btn& b) { arrow (g, b.getLocalBounds().toFloat(), dir, 6); };
        add ("Hear it", [this, d] { p.tap (d); }, 225, 58, 250, 42)->draw = [this, d] (Graphics& g, Btn&) { txt (g, drumName (d), 0, 0, 250, 24, 20, bold, ON, Justification::centred); txt (g, "from " + p.kit[(size_t) d]->getCurrentChoiceName(), 0, 24, 250, 17, 12.5f, medium, 0xff7a3a52, Justification::centred); };
        for (int i = 0; i < numDrumParams; ++i)
        {
            const auto& q = drumParams[i]; const int x = 26 + q.group * 231, y = 140 + i % 5 * 40; auto& par = *p.dp[(size_t) d][(size_t) i];
            if (i == dBack) { add (drumName (d) + " backwards", [this, d, &par] { p.set (&par, p.get (&par) > .5f ? 0.f : 1.f); if (! p.isPlaying()) p.tap (d); }, x, y, 186, 40)->draw = [this, &par] (Graphics& g, Btn&) { txt (g, "Backwards", 0, 0, 120, 40, 13, semi, ON); toggle (g, 152, 11, p.get (&par) > .5f); }; continue; }
            auto s = std::make_unique<Slide> (par, drumName (d) + " " + q.name); s->setBounds (x - 6, y, 198, 40);
            s->draw = [i, d, &q] (Graphics& g, Slide& v)
            {
                const float z = (float) v.getValue(), w = v.part(); const int n = juce::roundToInt (z * 100); const bool two = q.min < 0;
                const String val = i == dPitch ? signedText (juce::roundToInt (z)) : i == dPan ? (n ? (n < 0 ? "L" : "R") + String (std::abs (n)) : String ("centre")) : i == dTime ? signedText (juce::roundToInt (z)) + " ms" : i == dStutter ? (z > .5f ? U ("×") + String (juce::roundToInt (z) + 1) : String ("off")) : two ? signedText (n) : String (n);
                txt (g, q.name, 6, 5, 100, 16, 13, semi, ON); txt (g, q.hint, 12 + widthOf (q.name, 13, semi), 5, 100, 16, 11.5f, medium, GREY); txt (g, val, 120, 5, 72, 16, 11.5f, medium, ON, Justification::right);
                const float x0 = 6 + (two ? juce::jmin (.5f, w) : 0) * 186, x1 = 6 + (two ? juce::jmax (.5f, w) : w) * 186; g.setColour (Colour (0xffffcfdf)); g.fillRoundedRectangle (6, 26, 186, 6, 3);
                if (two) { g.setColour (Colour (0xffd98aa6)); g.fillRect (Rect (98, 25, 2, 8)); } g.setColour (Colour (PINK)); g.fillRoundedRectangle (x0, 26, x1 - x0, 6, 3); dot (g, 6 + w * 186, 29, 6, ON);
            };
            s->released = [this, d] { if (! p.isPlaying()) p.tap (d); }; card.addAndMakeVisible (*s); slides.push_back (std::move (s));
        }
        solid ("Reset this drum", [this, d] { p.resetDrum (d); }, 26, 356, 128, PILL, ON);
        add ("Play or stop the groove", [this] { p.isPlaying() ? p.stopGroove() : p.startGroove(); }, 458, 356, 136, 30)->draw = [this] (Graphics& g, Btn& b) { const bool on = p.isPlaying(); pill (g, b.getLocalBounds().toFloat(), on ? STOP : PILL); txt (g, on ? "Stop" : "Play the groove", 0, 0, 136, 30, 12.5f, semi, on ? INK : ON, Justification::centred); };
        solid ("Done", [this] { e.close(); }, 602, 356, 72, ON, INK);
        card.draw = [this, d] (Graphics& g) { const String cap[] = { "only for " + p.kit[(size_t) d]->getCurrentChoiceName(), "stays when you swap", "stays when you swap" }; const char* n[] = { "Sound", "Mix", "Goofy" }; for (int c = 0; c < 3; ++c) { const float x = 26 + (float) c * 231; txt (g, n[c], x, 116, 80, 20, 13, semi, ON); txt (g, cap[c], x + widthOf (n[c], 13, semi) + 7, 116, 150, 20, 11.5f, medium, GREY); } };
        update = [this] { repaintAll(); };
    }

    void buildHelp()
    {
        size (760, 440);
        static const char* const lines[6][2] = { { "Play a groove", "Pick one at the top, then click a block below. Each has an intro, verse, chorus, fills, a break and an ending." },
            { "Drag it into your song", "Drag any block onto a track. It lands as MIDI on a Konfekte track, or as audio if you choose that in settings." },
            { "Turn up Chaos", "Adds rolls, stutters and extra hits, but never moves the kick. New chaos gives you different ones." },
            { "Mix the drums", "Every star is a drum. The arrows under it change its kit, the bar is its volume, and the padlock keeps it when you change the rest." },
            { "Go deeper", "Click a star for pitch, length, reverb and more. Double-click any knob to reset it." },
            { "In a hurry?", "Press Dice until it sounds good." } };
        card.draw = [] (Graphics& g)
        {
            txt (g, "How it works", 30, 20, 300, 30, 24, bold, ON);
            for (int i = 0; i < 6; ++i)
            {
                const float y = 66 + 59 * (float) i; star (g, 50, y + 22, 15, i % 2 ? ON : PINK, i % 2 ? PINK : INK, 3); txt (g, lines[i][0], 86, y, 620, 20, 17, bold, ON);
                juce::AttributedString a; a.append (String (lines[i][1]).toLowerCase().replace ("midi", "MIDI"), font (14, medium), Colour (GREY)); a.draw (g, { 86, y + 20, 640, 38 });
            }
        };
    }

    void buildKits()
    {
        size (740, 354);
        for (int i = 0; i < numKits; ++i)
        {
            const String id = "k" + String (i); add (kitName (i), [this, id] { choose (id); }, 26 + i % 3 * 231, 75 + i / 3 * 54, 225, 48)->draw = [this, i, id] (Graphics& g, Btn&) { const bool on = p.current == id; pill (g, { 0, 0, 225, 48 }, on ? ON : OFF, 8); txt (g, kitName (i), 12, 8, 205, 17, 13, semi, on ? INK : SOFT); txt (g, kitInfo (i), 12, 25, 205, 15, 11.5f, medium, on ? INK : SOFT); };
        }
        name.setTextToShowWhenEmpty ("Name it", Colour (GREY)); style (name); name.setBounds (446, 302, 120, 30); card.addChildComponent (name); name.onReturnKey = [this] { p.saveMix (name.getText()); name.clear(); };
        save = solid ("Save your mix", [this] { p.saveMix (name.getText()); name.clear(); }, 572, 302, 116, ON, INK);
        shelf.setViewedComponent (&row, false); shelf.setScrollBarsShown (false, true); shelf.setScrollBarThickness (6); card.addAndMakeVisible (shelf);
        card.draw = [] (Graphics& g) { txt (g, "Drum kits", 26, 20, 300, 20, 15, bold, ON); txt (g, U ("Changes every drum you haven’t locked, and the effects."), 26, 41, 500, 18, 12, medium, GREY); txt (g, "Yours", 26, 302, 60, 30, 13, semi, ON); };
        update = [this]
        {
            const bool can = p.current == "mix" || p.kept() > 0; name.setVisible (can); save->setVisible (can); shelf.setBounds (78, 302, can ? 360 : 636, 40);
            mine.clear(); int x = 0;
            for (auto& id : p.presets()) if (id[0] == 'm')
            {
                const auto n = p.title (id); const int w = juce::roundToInt (widthOf (n, 12.5f, semi)) + 22; auto b = std::make_unique<Btn> (n, [this, id] { choose (id); }); b->setBounds (x, 0, w, 30); x += w + 6;
                b->draw = [this, n, id, w] (Graphics& g, Btn&) { const bool on = p.current == id; pill (g, { 0, 0, (float) w, 30 }, on ? ON : OFF, 8); txt (g, n, 0, 0, (float) w, 30, 12.5f, semi, on ? INK : SOFT, Justification::centred); }; row.addAndMakeVisible (*b); mine.push_back (std::move (b));
            }
            row.setSize (juce::jmax (1, x), 30); repaintAll();
        };
        update();
    }
    void choose (const String& id) { auto& pr = p; juce::MessageManager::callAsync ([&pr, id, safe = SafePointer<Window> (this)] { if (safe) pr.load (id, pr.library->settings.getBoolValue ("taste", true)); }); }     // later, because loading rebuilds the button that was clicked

    void style (juce::TextEditor& t) { t.setFont (font (12.5f, medium)); t.setIndents (10, 7); }

    void buildGrooves()
    {
        size (860, 474); style (name); name.setTextToShowWhenEmpty ("name or style", Colour (GREY)); name.setText (e.query, false); name.setBounds (120, 20, 220, 30); name.onTextChange = [this] { e.query = name.getText(); list(); }; card.addAndMakeVisible (name);
        int x = 26, y = 60; auto wide = [] (const String& t) { return juce::roundToInt (widthOf (t, 11.5f, semi)) + 20; };
        auto place = [&] (const String& n, std::function<bool()> on, std::function<void()> f) { const int w = wide (n); if (x + w > 834) { x = 26; y += 31; } chip (n, std::move (on), std::move (f), x, y, w, 26, 11.5f, 13); x += w + 5; };
        for (int i = -1; i < p.library->groups.size(); ++i) place (i < 0 ? String ("All styles") : p.library->groups[i], [this, i] { return e.style == i; }, [this, i] { e.style = i; list(); });
        x = 26; y += 36; for (int i = 0; i < 5; ++i) place (tempos[i].name, [this, i] { return e.tempo == i; }, [this, i] { e.tempo = i; list(); });
        shelf.setViewedComponent (&row, false); shelf.setScrollBarsShown (true, false); shelf.setScrollBarThickness (10); shelf.setBounds (26, y + 38, 808, 284); card.addAndMakeVisible (shelf);
        card.draw = [this] (Graphics& g) { txt (g, "Grooves", 26, 20, 90, 30, 15, bold, ON); txt (g, String (shown) + " of " + String ((int) p.library->families.size()) + " grooves", 352, 20, 200, 30, 12, medium, GREY); };
        update = [this] { repaintAll(); }; list();
    }
    void list()
    {
        mine.clear(); int i = 0;
        for (int f : e.found())
        {
            const auto& fam = p.library->families[(size_t) f]; auto b = std::make_unique<Btn> (fam.name, [this, f] { e.pickFamily (f, true); }); b->setBounds (i % 4 * 199, i / 4 * 39, 194, 34); ++i;
            b->draw = [this, f, &fam] (Graphics& g, Btn&) { const bool on = p.family == f; pill (g, { 0, 0, 194, 34 }, on ? ON : OFF, 7); txt (g, fam.name, 11, 0, 145, 34, 12.5f, semi, on ? INK : SOFT); txt (g, (fam.signature() == "4/4" ? String() : fam.signature() + "   ") + String (fam.bpm), 100, 0, 83, 34, 11.5f, medium, on ? INK : SOFT, Justification::right); };
            row.addAndMakeVisible (*b); mine.push_back (std::move (b));
        }
        shown = i; row.setSize (794, juce::jmax (1, (i + 3) / 4 * 39)); shelf.setViewPosition (0, 0); repaintAll(); e.view().repaint();
    }

    // ---- settings ----
    struct Row { String name; std::function<void (Graphics&, float, float)> paint; };
    void buildSettings()
    {
        size (940, p.multi->get() ? 520 : 300); auto& s = p.library->settings;
        const auto redo = [this] { juce::MessageManager::callAsync ([safe = SafePointer<Window> (this)] { if (safe) safe->e.open (Panel::settings); }); };
        struct Col { int x, y; }; Col c { 26, 82 };
        auto labels = std::make_shared<std::vector<std::pair<String, juce::Point<int>>>>();
        auto label = [&] (const String& n) { labels->push_back ({ n, { c.x, c.y } }); };
        auto seg = [&] (const String& n, juce::StringArray names, std::function<int()> now, std::function<void (int)> go)
        {
            label (n); int w = 0; for (auto& t : names) w += juce::roundToInt (widthOf (t, 12, semi)) + 20; int x = c.x + 270 - w; const int x0 = x;
            backs.push_back ({ (float) x0, (float) c.y + 2, (float) w, 23 });
            for (int i = 0; i < names.size(); ++i) { const auto t = names[i]; const int ww = juce::roundToInt (widthOf (t, 12, semi)) + 20; add (n + ": " + t, [this, go, i] { go (i); repaintAll(); }, x, c.y + 2, ww, 23)->draw = [t, ww, now, i] (Graphics& g, Btn&) { const bool on = now() == i; if (on) pill (g, { 0, 0, (float) ww, 23 }, ON); txt (g, t, 0, 0, (float) ww, 23, 12, semi, on ? INK : SOFT, Justification::centred); }; x += ww; }
            c.y += 27;
        };
        auto pick = [&] (const String& n, juce::StringArray names, int now, std::function<void (int)> go, int w = 124)
        {
            label (n); auto b = std::make_unique<juce::ComboBox> (n); for (auto& t : names) t = t.toLowerCase(); b->addItemList (names, 1); b->setSelectedItemIndex (now, juce::dontSendNotification); b->setTitle (n); b->setBounds (c.x + 270 - w, c.y + 2, w, 23); auto* raw = b.get(); b->onChange = [raw, go] { go (raw->getSelectedItemIndex()); }; b->setWantsKeyboardFocus (false);
            card.addAndMakeVisible (*b); combos.push_back (std::move (b)); c.y += 27;
        };
        auto onOff = [&] (const String& n, std::function<bool()> now, std::function<void (bool)> go) { lines.push_back (c.y); add (n, [this, now, go] { go (! now()); repaintAll(); }, c.x, c.y, 270, 27)->draw = [n, now] (Graphics& g, Btn&) { txt (g, n, 0, 0, 230, 27, 12.5f, medium, ON); toggle (g, 236, 4, now()); }; linesX.push_back (c.x); c.y += 27; };
        auto note = [&] (const String& t) { notes.push_back ({ t, { (float) c.x, (float) c.y + 8, 270, 120 } }); };

        const bool m = p.multi->get();
        seg ("Mode", { "Stereo", "Multi-output" }, [this] { return p.multi->get() ? 1 : 0; }, [this, redo] (int i) { p.set (p.multi, (float) i); redo(); });
        if (m)
        {
            juce::StringArray pairs; for (int i = 0; i < numPairs; ++i) pairs.add (String (i * 2 + 1) + U ("–") + String (i * 2 + 2) + (i ? "" : " (main)"));
            for (int i = 0; i <= numDrums; ++i) { const int d = i; pick (d < numDrums ? drumName (d) : String ("Space (reverb)"), pairs, p.out[(size_t) d]->getIndex(), [this, d] (int v) { p.set (p.out[(size_t) d], (float) v); }); }
            onOff ("Send drums clean, no effects", [this] { return p.clean->get(); }, [this] (bool v) { p.set (p.clean, v); });
        }
        note (m ? "Load the multi-output version of Konfekte in your DAW first, or you will only hear what is set to 1-2." : "Everything comes out on one channel.");
        c = { 335, 82 };
        seg ("Drag into DAW as", { "MIDI", "Audio" }, [&s] { return s.getValue ("drag", "midi") == "audio" ? 1 : 0; }, [&s] (int i) { s.setValue ("drag", i ? "audio" : "midi"); });
        seg ("Tempo", { U ("DAW’s"), U ("Groove’s own") }, [&s] { return s.getValue ("tempo", "host") == "own" ? 1 : 0; }, [&s] (int i) { s.setValue ("tempo", i ? "own" : "host"); });
        label (p.library->replaced ? "Your own sounds: " + String (p.library->replaced) : String ("Your own sounds"));
        for (int i = 0; i < 2; ++i) { const String t = i ? "Reload" : "Open folder"; const int w = i ? 60 : 88; add (t, [this, i, redo] { if (i) { p.reloadSounds(); redo(); } else { Library::prepareSoundsFolder(); Library::soundsFolder().startAsProcess(); } }, c.x + 270 - (i ? 60 : 154), c.y + 2, w, 23)->draw = [t, w] (Graphics& g, Btn&) { pill (g, { 0, 0, (float) w, 23 }, PILL); txt (g, t, 0, 0, (float) w, 23, 12, semi, ON, Justification::centred); }; }
        c.y += 27;
        note (U ("Drop your own WAVs into a drum’s folder and press Reload to swap a sound."));
        c = { 644, 82 };
        pick ("Keyboard feel", { "Light touch", "Normal", "Heavy touch", "Always full" }, p.feel->getIndex(), [this] (int i) { p.set (p.feel, (float) i); });
        onOff ("Closed hat cuts the open hat", [this] { return p.choke->get(); }, [this] (bool v) { p.set (p.choke, v); });
        onOff ("Play a taste when I switch kits", [&s] { return s.getBoolValue ("taste", true); }, [&s] (bool v) { s.setValue ("taste", v); });
        onOff ("Move with the beat", [&s] { return s.getBoolValue ("moves", true); }, [&s] (bool v) { s.setValue ("moves", v); });
        juce::StringArray kits; for (int k = 0; k < numKits; ++k) kits.add (kitName (k));
        if (e.updates.available()) onOff ("Tell me about new versions", [this] { return e.updates.enabled(); }, [this] (bool v) { e.updates.setEnabled (v); });
        pick ("Open Konfekte with", kits, s.getIntValue ("first", 0), [&s] (int i) { s.setValue ("first", i); });
        const int sizes[] = { 75, 100, 130 }, z = s.getIntValue ("size", 100);
        pick ("Window size", { "Small", "Normal", "Large" }, z < 90 ? 0 : z > 115 ? 2 : 1, [this] (int i) { const int q[] = { 75, 100, 130 }; e.setZoom (q[i]); }); juce::ignoreUnused (sizes);
        card.draw = [this, labels] (Graphics& g)
        {
            txt (g, "Settings", 26, 20, 200, 20, 15, bold, ON); txt (g, "Konfekte " JucePlugin_VersionString, 110, 21, 120, 20, 11.5f, medium, GREY); const char* n[] = { "Outputs", "Grooves and sounds", "Playing and window" }; for (int i = 0; i < 3; ++i) txt (g, n[i], 26 + (float) i * 309, 56, 270, 20, 12.5f, semi, GREY);
            g.setColour (Colour (0xffffcfdf)); for (auto& l : *labels) g.fillRect (l.second.x, l.second.y, 270, 1); for (size_t i = 0; i < lines.size(); ++i) g.fillRect (linesX[i], lines[i], 270, 1);
            for (auto& l : *labels) txt (g, l.first, (float) l.second.x, (float) l.second.y, 200, 27, 12.5f, medium, ON);
            for (auto& b : backs) pill (g, b, PILL);
            for (auto& t : notes) { juce::AttributedString a; a.append (t.first.toLowerCase(), font (11.5f, medium), Colour (GREY)); a.setLineSpacing (2); a.draw (g, t.second); }
        };
        update = [this] { repaintAll(); };
    }

    juce::Image behind; std::function<void()> update;
    juce::Component row; juce::Viewport shelf; juce::TextEditor name; Btn* save = nullptr; int shown = 0;
    std::vector<std::unique_ptr<Btn>> buttons, mine; std::vector<std::unique_ptr<Slide>> slides; std::vector<std::unique_ptr<juce::ComboBox>> combos;
    std::vector<Rect> backs; std::vector<int> lines, linesX; std::vector<std::pair<String, Rect>> notes;
};

//==============================================================================
KonfekteEditor::KonfekteEditor (KonfekteProcessor& q) : AudioProcessorEditor (q), p (q)
{
    setLookAndFeel (&look); main = std::make_unique<MainView> (*this); addAndMakeVisible (*main);
    setOpaque (true); setResizable (true, false); getConstrainer()->setFixedAspectRatio ((double) W / H); setResizeLimits (W / 2, H / 2, W * 2, H * 2);
    const int z = juce::jlimit (50, 200, p.library->settings.getIntValue ("size", 100)); setSize (W * z / 100, H * z / 100);
    updates.windowOpened(); startTimerHz (60); if (! p.library->settings.getBoolValue ("seenHelp", false)) { p.library->settings.setValue ("seenHelp", true); open (Panel::help); }
}
KonfekteEditor::~KonfekteEditor() { stopTimer(); window.reset(); main.reset(); setLookAndFeel (nullptr); }
void KonfekteEditor::setZoom (int z) { p.library->settings.setValue ("size", z); setSize (W * z / 100, H * z / 100); }
void KonfekteEditor::resized() { const auto t = juce::AffineTransform::scale ((float) getWidth() / W); if (main) main->setTransform (t); if (window) window->setTransform (t); }
void KonfekteEditor::open (Panel k, int d)
{
    if (d >= 0) drum = d;
    // built a moment later: the click that asked for it may come from the window that goes away
    juce::MessageManager::callAsync ([safe = SafePointer<KonfekteEditor> (this), k]
    {
        if (safe == nullptr) return; auto& s = *safe; s.window.reset(); s.panel = k; if (k == Panel::none) return;
        s.window = std::make_unique<Window> (s, k, s.drum); s.addAndMakeVisible (*s.window); s.resized(); s.window->grabKeyboardFocus();
    });
}
void KonfekteEditor::frame()
{
    if (const int v = p.version.load(); v != seen) { seen = v; main->refresh(); if (window) window->refresh(); }
    if (const int c = updates.change.load(); c != seenNews) { seenNews = c; main->showNews(); }
    if (! window) main->tick();
}
std::vector<int> KonfekteEditor::found() const
{
    std::vector<int> r; const auto q = query.trim(); const auto& l = *p.library;
    for (size_t i = 0; i < l.families.size(); ++i) { const auto& f = l.families[i]; if ((style < 0 || f.group == style) && f.bpm >= tempos[tempo].lo && f.bpm <= tempos[tempo].hi && (q.isEmpty() || (f.name + " " + l.groups[f.group] + " " + f.signature()).containsIgnoreCase (q))) r.push_back ((int) i); }
    return r;
}
void KonfekteEditor::stepGroove (int by)
{
    const auto l = found(); if (l.empty()) return; const auto it = std::find (l.begin(), l.end(), p.family); const int n = (int) l.size();
    pickFamily (l[(size_t) (it == l.end() ? 0 : ((int) (it - l.begin()) + by + n) % n)], false);
}
void KonfekteEditor::pickFamily (int f, bool play) { const bool was = p.isPlaying(); p.family = f; p.section = 1; p.variation = 0; if (play || was) p.startGroove(); ++p.version; }
