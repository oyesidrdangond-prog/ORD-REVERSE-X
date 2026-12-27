#include "PluginEditor.h"

using R = juce::Rectangle<int>;
namespace {
const juce::Colour gold (0xffd9a84e), goldHi (0xfffff0bd), goldLo (0xff6e4a16), cream (0xffffe6b0),
                   red (0xffff2a1c), black (0xff080605), panel (0xff120d08);
const R recBtn (60, 222, 104, 104), armBtn (58, 348, 100, 34), playBtn (1230, 245, 102, 82), wave (196, 158, 990, 226),
        autoBtn (297, 517, 105, 40), ghostBtn (560, 94, 420, 34), viewBtn (1040, 164, 140, 28), exportBtn (1208, 345, 145, 34),
        processBtn (880, 164, 150, 28), drawerArea (20, 700, 1496, 300);
const R titles[] = { R (70, 425, 230, 44), R (470, 425, 260, 44), R (920, 425, 230, 44) };

juce::Font font (float h, bool italic = false)
{
    return juce::Font (juce::FontOptions (h, italic ? juce::Font::bold | juce::Font::italic : juce::Font::bold));
}
juce::ColourGradient metal (juce::Rectangle<float> b)
{
    juce::ColourGradient g (goldHi, b.getX(), b.getY(), goldLo, b.getRight(), b.getBottom(), false);
    g.addColour (0.25, gold); g.addColour (0.5, juce::Colour (0xff8a621f)); g.addColour (0.72, goldHi.darker (0.15f));
    return g;
}
juce::Path bevel (juce::Rectangle<float> b, float c)
{
    juce::Path p;
    p.startNewSubPath (b.getX() + c, b.getY()); p.lineTo (b.getRight() - c, b.getY()); p.lineTo (b.getRight(), b.getY() + c);
    p.lineTo (b.getRight(), b.getBottom() - c); p.lineTo (b.getRight() - c, b.getBottom()); p.lineTo (b.getX() + c, b.getBottom());
    p.lineTo (b.getX(), b.getBottom() - c); p.lineTo (b.getX(), b.getY() + c); p.closeSubPath();
    return p;
}
void frame (juce::Graphics& g, R r, float cut = 14.0f, bool glow = false)
{
    const auto b = r.toFloat();
    const auto p = bevel (b, cut);
    g.setGradientFill (juce::ColourGradient (panel.brighter (0.08f), b.getX(), b.getY(), black, b.getX(), b.getBottom(), false));
    g.fillPath (p);
    if (glow) { g.setColour (red.withAlpha (0.25f)); g.strokePath (p, juce::PathStrokeType (10.0f)); }
    g.setGradientFill (metal (b)); g.strokePath (p, juce::PathStrokeType (4.5f));
    g.setColour (goldHi.withAlpha (0.35f)); g.strokePath (bevel (b.reduced (6), cut - 3), juce::PathStrokeType (1.0f));
}
void text (juce::Graphics& g, const juce::String& s, R r, float h, juce::Colour c = cream, bool italic = false)
{
    g.setColour (c); g.setFont (font (h, italic)); g.drawText (s, r, juce::Justification::centred, false);
}
void goldText (juce::Graphics& g, const juce::String& s, R r, float h, juce::Justification j = juce::Justification::centredLeft)
{
    g.setFont (font (h, true));
    g.setColour (black); g.drawText (s, r.translated (2, 3), j, false);
    g.setGradientFill (juce::ColourGradient (goldHi, 0, (float) r.getY(), goldLo.brighter (0.4f), 0, (float) r.getBottom(), false));
    g.drawText (s, r, j, false);
}
void led (juce::Graphics& g, juce::Point<float> c, float rad, bool on)
{
    if (on) { g.setColour (red.withAlpha (0.3f)); g.fillEllipse (c.x - rad * 2, c.y - rad * 2, rad * 4, rad * 4); }
    g.setColour (on ? red : juce::Colour (0xff3a100c)); g.fillEllipse (c.x - rad, c.y - rad, rad * 2, rad * 2);
}
}

GoldLook::GoldLook()
{
    setColour (juce::ComboBox::textColourId, cream);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, cream);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, goldLo);
}
juce::Font GoldLook::getComboBoxFont (juce::ComboBox&) { return font (20.0f); }

void GoldLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&)
{
    const auto b = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (3);
    const float d = std::min (b.getWidth(), b.getHeight()), r = d * 0.5f, cx = b.getCentreX(), cy = b.getCentreY();
    auto circle = [&] (float rr) { return juce::Rectangle<float> (cx - rr, cy - rr, rr * 2, rr * 2); };
    const float ang = a0 + pos * (a1 - a0);
    g.setColour (black); g.fillEllipse (circle (r));
    juce::Path arc; arc.addCentredArc (cx, cy, r - 4, r - 4, 0, a0, ang, true);
    g.setColour (red.withAlpha (0.3f)); g.strokePath (arc, juce::PathStrokeType (8.0f));
    g.setColour (red); g.strokePath (arc, juce::PathStrokeType (2.5f));
    g.setGradientFill (metal (circle (r * 0.82f))); g.fillEllipse (circle (r * 0.82f));
    g.setColour (black.withAlpha (0.8f)); g.fillEllipse (circle (r * 0.68f));
    const auto cap = circle (r * 0.62f);
    g.setGradientFill (juce::ColourGradient (goldHi, cx - r * 0.4f, cy - r * 0.5f, goldLo, cx + r * 0.4f, cy + r * 0.6f, true));
    g.fillEllipse (cap);
    for (float rr = r * 0.12f; rr < r * 0.6f; rr += 3.0f) // cepillado del metal
    { g.setColour (goldHi.withAlpha (0.10f)); g.drawEllipse (circle (rr), 0.8f); }
    juce::Path mark; mark.addRoundedRectangle (-2.0f, -r * 0.6f, 4.0f, r * 0.32f, 2.0f);
    g.setColour (black); g.fillPath (mark, juce::AffineTransform::rotation (ang).translated (cx, cy));
}

void GoldLook::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    const auto b = juce::Rectangle<int> (w, h).toFloat().reduced (1.5f);
    g.setColour (black); g.fillRoundedRectangle (b, 6);
    g.setGradientFill (metal (b)); g.drawRoundedRectangle (b, 6, 2);
    juce::Path p; p.startNewSubPath ((float) w - 24, h * 0.42f); p.lineTo ((float) w - 18, h * 0.6f); p.lineTo ((float) w - 12, h * 0.42f);
    g.setColour (cream); g.strokePath (p, juce::PathStrokeType (2.5f));
}

Face::Face (OrdProcessor& p) : proc (p)
{
    setLookAndFeel (&look);
    setSize (1536, 1024);
    // cara principal: mismas posiciones que la imagen
    addKnob ("revAmount", "AMOUNT", { 92, 478, 142, 142 });
    addKnob ("threshold", "", { 316, 594, 68, 68 });
    addKnob ("rvAmount", "AMOUNT", { 474, 488, 112, 112 });
    addKnob ("rvSize", "SIZE", { 617, 488, 112, 112 });
    addKnob ("rvDecay", "DECAY", { 752, 488, 112, 112 });
    addKnob ("dlMs", "TIME", { 925, 488, 108, 108 });
    addKnob ("dlFeedback", "FEEDBACK", { 1059, 488, 108, 108 });
    addKnob ("dlMix", "MIX", { 1196, 488, 108, 108 });
    addKnob ("drive", "DRIVE", { 94, 769, 106, 106 });
    addKnob ("tone", "TONE", { 243, 769, 106, 106 });
    addKnob ("distMix", "MIX", { 390, 769, 106, 106 });
    addKnob ("wetDry", "WET / DRY", { 766, 767, 122, 122 });
    addKnob ("gain", "GAIN", { 1046, 769, 116, 116 });
    addChoice ("dlDiv", "TYPE", { 1346, 525, 128, 44 });
    addChoice ("distMode", "MODE", { 528, 800, 130, 46 });
    // paneles avanzados (se abren pulsando el titulo de la seccion)
    auto k = [&] (const char* id, const char* label, int d, int i) { addKnob (id, label, { 60 + i * 150, 780, 110, 110 }, d); };
    k ("revLength", "LENGTH", 1, 0); k ("revSpeed", "SPEED", 1, 1); k ("fadeIn", "FADE IN", 1, 2); k ("fadeOut", "FADE OUT", 1, 3);
    k ("rvPre", "PRE-DELAY", 2, 0); k ("rvDamp", "DAMPING", 2, 1); k ("rvWidth", "WIDTH", 2, 2); k ("rvMix", "MIX", 2, 3);
    addChoice ("rvRoute", "PROCESAMIENTO", { 720, 810, 220, 44 }, 2);
    k ("dlAmount", "AMOUNT", 3, 0); k ("dlWidth", "WIDTH", 3, 1); k ("dlFilter", "FILTER", 3, 2);
    addChoice ("dlMode", "FORMA", { 540, 810, 200, 44 }, 3);
    addChoice ("dlFeel", "FIGURA", { 770, 810, 160, 44 }, 3);
    addChoice ("dlSync", "TIEMPO", { 960, 810, 160, 44 }, 3);
    addChoice ("dlRoute", "PROCESAMIENTO", { 1150, 810, 220, 44 }, 3);
    k ("ghostDepth", "PROFUNDIDAD", 4, 0); k ("ghostMod", "MODULACION", 4, 1);
    openDrawer (0);
    startTimerHz (30);
}
Face::~Face() { setLookAndFeel (nullptr); }

Face::Knob& Face::addKnob (const char* id, const char* label, R area, int d)
{
    auto* kn = knobs.add (new Knob());
    kn->id = id; kn->label = label; kn->area = area; kn->drawer = d;
    kn->slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
    kn->slider.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    kn->slider.setBounds (area);
    addAndMakeVisible (kn->slider);
    kn->att = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, kn->slider);
    kn->slider.setDoubleClickReturnValue (true, proc.apvts.getParameter (id)->convertFrom0to1 (proc.apvts.getParameter (id)->getDefaultValue()));
    kn->slider.onValueChange = [this] { repaint(); };
    return *kn;
}

void Face::addChoice (const char* id, const char* label, R area, int d)
{
    auto* c = choices.add (new Choice());
    c->label = label; c->drawer = d; c->box.setBounds (area);
    if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id))) c->box.addItemList (p->choices, 1);
    else c->box.addItemList ({ "ms", "Sync DAW" }, 1);
    addAndMakeVisible (c->box);
    c->att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id, c->box);
}

void Face::openDrawer (int which)
{
    drawer = which;
    // con un panel avanzado abierto se oculta la fila inferior
    auto visible = [this] (int d, R r) { return d == 0 ? (drawer == 0 || ! drawerArea.intersects (r)) : d == drawer; };
    for (auto* k : knobs) k->slider.setVisible (visible (k->drawer, k->area));
    for (auto* c : choices) c->box.setVisible (visible (c->drawer, c->box.getBounds()));
    repaint();
}

void Face::setParam (const char* id, float value)
{
    auto* p = proc.apvts.getParameter (id);
    p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (value)); p->endChangeGesture();
    repaint();
}

juce::String Face::valueText (const juce::String& id) const
{
    const float v = proc.apvts.getRawParameterValue (id)->load();
    if (id == "threshold" || id == "gain") return juce::String (v, id == "gain" ? 1 : 0) + " dB";
    if (id == "rvDecay" || id == "revLength") return juce::String (v, 1) + " s";
    if (id == "revSpeed") return juce::String (v, 2) + " x";
    if (id == "rvPre") return juce::String (juce::roundToInt (v)) + " ms";
    if (id == "dlFilter") return juce::String (v / 1000.0f, 1) + " kHz";
    if (id == "dlMs")
    {
        if (proc.param ("dlSync") < 0.5f) return juce::String (juce::roundToInt (v)) + " ms";
        const char* div[] = { "1/1", "1/2", "1/4", "1/8", "1/16" }; const char* feel[] = { "", " D", " T" };
        return juce::String (div[(int) proc.param ("dlDiv")]) + feel[(int) proc.param ("dlFeel")];
    }
    return juce::String (juce::roundToInt (v * 100)) + "%";
}

void Face::timerCallback()
{
    // TIME queda ligado al tempo: al girarlo se pasa a milisegundos
    for (auto* k : knobs)
        if (k->id == "dlMs" && k->slider.isMouseButtonDown() && proc.param ("dlSync") > 0.5f) setParam ("dlSync", 0.0f);
    if (seenVersion != proc.version.load())
    {
        seenVersion = proc.version.load();
        const auto res = proc.getResult();
        isResult = showResult && res != nullptr && res->audio.size() > 0;
        if (isResult) { shown = res->audio; selStart = 0; selLen = res->swell; }
        else
        {
            shown = proc.getSource();
            selStart = ord::findOnset (shown, proc.getSourceRate(), proc.param ("threshold"));
            selLen = (size_t) (proc.param ("revLength") * proc.getSourceRate());
        }
    }
    repaint();
}

void Face::drawWave (juce::Graphics& g)
{
    frame (g, wave, 12);
    const auto a = wave.toFloat().reduced (10, 12);
    g.setColour (gold.withAlpha (0.08f));
    for (int i = 1; i < 16; ++i) g.drawVerticalLine ((int) (a.getX() + i * a.getWidth() / 16), a.getY(), a.getBottom());
    g.drawHorizontalLine ((int) a.getCentreY(), a.getX(), a.getRight());
    if (shown.size() == 0)
    {
        text (g, proc.recording ? "GRABANDO..." : proc.armed ? "ARMADO: ESPERANDO AUDIO" : "PULSA REC PARA CAPTURAR AUDIO", wave, 24, gold);
        return;
    }
    const float n = (float) shown.size();
    const float x0 = a.getX() + a.getWidth() * (float) selStart / n;
    const float x1 = std::min (a.getRight(), a.getX() + a.getWidth() * (float) (selStart + selLen) / n);
    g.setColour (red.withAlpha (0.18f)); g.fillRect (x0, a.getY(), x1 - x0, a.getHeight());
    g.setColour (isResult ? red : gold);
    for (int x = 0; x < (int) a.getWidth(); ++x)
    {
        const size_t i0 = (size_t) (x * (double) n / a.getWidth()), i1 = std::min (shown.size(), (size_t) ((x + 1) * (double) n / a.getWidth()) + 1);
        float m = 0; for (size_t i = i0; i < i1; ++i) m = std::max (m, std::abs (shown.l[i]));
        g.drawVerticalLine ((int) a.getX() + x, a.getCentreY() - m * a.getHeight() * 0.48f, a.getCentreY() + m * a.getHeight() * 0.48f + 1);
    }
    g.setColour (goldHi); g.fillRect (x0, a.getY(), 2.0f, a.getHeight()); g.fillEllipse (x0 - 9, a.getY() - 4, 20, 20);
    led (g, { x0 + 1, a.getY() + 6 }, 6, true);
}

// Los paneles avanzados tapan la fila inferior (sus controles se ocultan en openDrawer).
void Face::paint (juce::Graphics& g)
{
    g.fillAll (black);
    frame (g, { 8, 8, 1520, 1008 }, 34, true);
    // cabecera
    juce::Path head; head.startNewSubPath (370, 14); head.lineTo (1166, 14); head.lineTo (1092, 130); head.lineTo (444, 130); head.closeSubPath();
    g.setColour (panel); g.fillPath (head);
    g.setColour (red.withAlpha (0.3f)); g.strokePath (head, juce::PathStrokeType (11));
    g.setGradientFill (metal ({ 370, 14, 796, 116 })); g.strokePath (head, juce::PathStrokeType (6));
    for (int side = 0; side < 2; ++side)
    {
        juce::Path wing; wing.addQuadrilateral (268, 18, 322, 18, 420, 130, 372, 130);
        if (side == 1) wing.applyTransform (juce::AffineTransform::scale (-1, 1).translated (1536, 0));
        g.setGradientFill (metal (wing.getBounds())); g.fillPath (wing);
    }
    goldText (g, "ORD REVERSE X", { 370, 18, 796, 80 }, 78, juce::Justification::centred);
    const bool ghost = proc.param ("ghost") > 0.5f;
    text (g, "G H O S T    E F F E C T", ghostBtn, 24, ghost ? goldHi : cream.withAlpha (0.55f));
    led (g, { 572, 111 }, 6, ghost); led (g, { 964, 111 }, 6, ghost);
    const float hl[] = { 24, 44, 60, 40, 20 };
    for (int i = 0; i < 5; ++i) { g.setGradientFill (metal ({ 146.0f + i * 13, 26, 8, 60 })); g.fillRoundedRectangle (146.0f + i * 13, 56 - hl[i] / 2, 6, hl[i], 3); }
    goldText (g, "ORD MUSIC", { 90, 92, 180, 30 }, 24, juce::Justification::centred);
    for (int i = 0; i < 6; ++i) { g.setGradientFill (metal ({ 1308.0f, 30, 80, 60 })); g.fillRect (1308.0f + i * 14, 82.0f - (16 + i * 8), 7.0f, 16.0f + i * 8); }

    // REC
    frame (g, { 28, 142, 160, 255 }, 18);
    text (g, "REC", { 60, 168, 104, 32 }, 27);
    const auto rec = recBtn.toFloat();
    g.setGradientFill (metal (rec)); g.fillEllipse (rec);
    g.setColour (black); g.fillEllipse (rec.reduced (10));
    const bool on = proc.recording;
    if (on) { g.setColour (red.withAlpha (0.35f)); g.fillEllipse (rec.expanded (9)); }
    g.setGradientFill (juce::ColourGradient (on ? juce::Colour (0xffff8a6a) : juce::Colour (0xffc22a1c), rec.getCentreX(), rec.getCentreY() - 10,
                                             juce::Colour (on ? 0xffd01000 : 0xff4a0a06), rec.getRight(), rec.getBottom(), true));
    g.fillEllipse (rec.reduced (18));
    led (g, { 76, 365 }, 7, proc.armed || on); text (g, "ARM", { 92, 350, 62, 30 }, 20);

    drawWave (g);
    const auto btn = [&] (R r, const juce::String& s, bool lit) { frame (g, r, 6, lit); text (g, s, r, 15, lit ? goldHi : cream); };
    btn (viewBtn, isResult ? "RESULTADO" : "ORIGINAL", isResult);
    if (proc.param ("auto") < 0.5f) btn (processBtn, "PROCESAR", true);

    frame (g, { 1197, 142, 165, 255 }, 18);
    text (g, "PLAYBACK", { 1197, 170, 165, 30 }, 20);
    frame (g, playBtn, 10, proc.playing);
    juce::Path tri;
    if (proc.playing) tri.addRectangle (1266, 271, 30, 30); else tri.addTriangle (1267, 266, 1267, 306, 1300, 286);
    g.setGradientFill (metal (tri.getBounds())); g.fillPath (tri);
    btn (exportBtn, "WAV  (arrastrar)", false);

    frame (g, { 1372, 142, 140, 255 }, 18);
    text (g, "OUTPUT", { 1372, 170, 140, 30 }, 20);
    for (int c = 0; c < 2; ++c)
    {
        const float db = juce::Decibels::gainToDecibels (c == 0 ? proc.levelL.load() : proc.levelR.load(), -48.0f);
        for (int i = 0; i < 14; ++i)
        {
            const bool lit = db > -48.0f + i * 3.6f;
            g.setColour ((i > 11 ? red : i > 8 ? juce::Colour (0xffffa21f) : gold).withAlpha (lit ? 1.0f : 0.15f));
            g.fillRect (1398 + c * 52, 345 - i * 10, 36, 7);
        }
        text (g, c == 0 ? "L" : "R", { 1398 + c * 52, 360, 36, 26 }, 20);
    }

    // secciones
    const R sections[] = { { 28, 415, 373, 280 }, { 446, 415, 434, 280 }, { 896, 415, 612, 280 },
                           { 28, 710, 660, 282 }, { 702, 710, 265, 282 }, { 981, 710, 527, 282 } };
    for (auto& s : sections) frame (g, s, 16, true);
    goldText (g, "REVERSE  >", titles[0].withTrimmedLeft (52), 30);
    goldText (g, "REVERB  >", titles[1].withTrimmedLeft (92), 30);
    goldText (g, "DELAY  >", titles[2].withTrimmedLeft (76), 30);
    goldText (g, "DISTORTION", { 138, 718, 280, 44 }, 30);
    goldText (g, "MIX", { 808, 718, 120, 44 }, 30);
    goldText (g, "OUTPUT", { 1076, 718, 200, 44 }, 30);
    juce::Path bolt; bolt.addTriangle (100, 428, 82, 454, 96, 452); bolt.addTriangle (92, 446, 108, 444, 88, 470);
    g.setGradientFill (metal (bolt.getBounds())); g.fillPath (bolt);
    bolt.applyTransform (juce::AffineTransform::translation (8, 293)); g.setGradientFill (metal (bolt.getBounds())); g.fillPath (bolt);
    for (int i = 0; i < 6; ++i)
    {
        g.setGradientFill (metal ({ 478, 428, 60, 40 }));
        g.fillRect (482 + i * 10, 449 - (6 + (i % 3) * 7), 5, 12 + (i % 3) * 14);
    }
    g.setGradientFill (metal ({ 926, 428, 50, 40 })); g.drawEllipse (930, 434, 28, 28, 4); g.fillRect (942, 439, 4, 12); g.fillRect (958, 446, 16, 4);
    g.setGradientFill (metal ({ 744, 724, 320, 36 }));
    for (int i = 0; i < 3; ++i) { g.fillRect (750 + i * 14, 726, 4, 30); g.fillRect (746 + i * 14, 732 + (i % 2) * 12, 12, 6); g.fillRect (1022 + i * 13, 750 - i * 9, 8, 8 + i * 9); }

    g.setColour (gold.withAlpha (0.4f)); g.fillRect (283, 475, 2, 200);
    text (g, "AUTO", { 297, 470, 105, 22 }, 17); text (g, "REVERSE", { 297, 490, 105, 22 }, 17);
    const bool autoOn = proc.param ("auto") > 0.5f;
    frame (g, autoBtn, 6);
    led (g, { autoOn ? 362.0f : 336.0f, 537 }, 9, autoOn);
    text (g, "THRESHOLD", { 297, 570, 105, 22 }, 15);

    // tres iconos de forma del delay: Stereo / Ping Pong / Mono
    const int mode = (int) proc.param ("dlMode");
    for (int i = 0; i < 3; ++i)
    {
        const R r (1343 + i * 45, 606, 43, 46);
        frame (g, r, 5, mode == i);
        text (g, i == 0 ? "ST" : i == 1 ? "PP" : "MO", r, 15, mode == i ? goldHi : cream);
    }
    // valvula
    const bool hot = proc.param ("distMix") > 0 && proc.param ("drive") > 0;
    g.setColour (juce::Colour (0xffff9a20).withAlpha (hot ? 0.25f : 0.08f)); g.fillEllipse (562, 866, 70, 90);
    g.setGradientFill (metal ({ 575, 862, 44, 90 })); g.drawRoundedRectangle (577, 866, 40, 68, 18, 2.5f); g.fillRect (574, 934, 46, 18);
    g.drawRect (589, 888, 16, 40, 2);

    // vumetro de aguja
    const R vu (1196, 768, 292, 150);
    frame (g, vu, 42);
    const float cx = (float) vu.getCentreX(), cy = 935.0f;
    const auto angle = [] (float db) { return juce::jmap (juce::jlimit (-24.0f, 6.0f, db), -24.0f, 6.0f, -0.85f, 0.85f); };
    for (const int db : { -24, -12, -6, 0, 6 })
    {
        const float a = angle ((float) db), s = std::sin (a), c = std::cos (a);
        g.setColour (db > 0 ? red : cream); g.drawLine (cx + s * 112, cy - c * 112, cx + s * 126, cy - c * 126, 3);
        text (g, (db > 0 ? "+" : "") + juce::String (db), R (0, 0, 40, 20).withCentre ({ (int) (cx + s * 142), (int) (cy - c * 142) }), 15, db > 0 ? red : cream);
    }
    const float a = angle (juce::Decibels::gainToDecibels (std::max (proc.levelL.load(), proc.levelR.load()), -60.0f));
    g.saveState(); g.reduceClipRegion (vu.reduced (8));
    g.setColour (red); g.drawLine (cx, cy, cx + std::sin (a) * 130, cy - std::cos (a) * 130, 3);
    g.restoreState();

    // nombres y valores de las perillas
    for (auto* k : knobs)
        if (k->drawer == 0)
        {
            const R v (k->area.getCentreX() - 60, k->area.getBottom() + 2, 120, 56);
            if (k->id == "threshold") { text (g, valueText (k->id), v.withHeight (22), 18); continue; }
            text (g, k->label, v.withHeight (24), 19);
            const auto box = v.withTrimmedTop (27).reduced (14, 0);
            g.setColour (black); g.fillRoundedRectangle (box.toFloat(), 7);
            text (g, valueText (k->id), box, 21);
        }
    for (auto* c : choices) if (c->drawer == 0) text (g, c->label, c->box.getBounds().translated (0, -30).withHeight (24), 17);
    goldText (g, "ORD MUSIC", { 668, 993, 200, 22 }, 16, juce::Justification::centred);

    if (drawer == 0) return;
    frame (g, drawerArea, 20, true);
    const char* names[] = { "", "REVERSE - AVANZADO", "REVERB - AVANZADO", "DELAY - AVANZADO", "GHOST" };
    goldText (g, names[drawer], { 60, 715, 500, 44 }, 30);
    text (g, "CERRAR  X", { 1360, 720, 130, 30 }, 18);
    for (auto* k : knobs)
        if (k->drawer == drawer)
        {
            const R v (k->area.getCentreX() - 70, k->area.getBottom() + 4, 140, 24);
            text (g, k->label, v, 18); text (g, valueText (k->id), v.translated (0, 28), 20, goldHi);
        }
    for (auto* c : choices) if (c->drawer == drawer) text (g, c->label, c->box.getBounds().translated (0, -30).withHeight (24), 17);
}

void Face::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.getPosition();
    dragging = false;
    if (drawer != 0 && drawerArea.contains (p)) { if (R (1360, 720, 130, 30).contains (p)) openDrawer (0); return; }
    if (recBtn.contains (p)) proc.toggleRecord();
    else if (armBtn.contains (p)) { if (! proc.recording) proc.armed = ! proc.armed; }
    else if (playBtn.contains (p)) proc.togglePlay();
    else if (autoBtn.contains (p)) { const bool on = proc.param ("auto") < 0.5f; setParam ("auto", on ? 1.0f : 0.0f); if (on) proc.requestRender(); }
    else if (ghostBtn.contains (p)) { const bool on = proc.param ("ghost") < 0.5f; setParam ("ghost", on ? 1.0f : 0.0f); openDrawer (on ? 4 : 0); }
    else if (viewBtn.contains (p)) { showResult = ! showResult; seenVersion = -1; }
    else if (processBtn.contains (p) && proc.param ("auto") < 0.5f) proc.requestRender();
    else for (int i = 0; i < 3; ++i)
    {
        if (titles[i].contains (p)) openDrawer (drawer == i + 1 ? 0 : i + 1);
        if (R (1343 + i * 45, 606, 43, 46).contains (p)) setParam ("dlMode", (float) i);
    }
}

// Arrastrar la onda o el boton WAV a una pista de Ableton suelta el audio procesado.
void Face::mouseDrag (const juce::MouseEvent& e)
{
    const auto start = e.getMouseDownPosition();
    if (dragging || e.getDistanceFromDragStart() < 8 || ! (wave.contains (start) || exportBtn.contains (start))) return;
    dragging = true;
    const auto f = proc.exportWav (juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("ORD REVERSE X"));
    if (f.existsAsFile()) performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
}

void Face::mouseUp (const juce::MouseEvent& e)
{
    if (dragging || ! exportBtn.contains (e.getMouseDownPosition()) || e.getDistanceFromDragStart() >= 8) return;
    chooser = std::make_unique<juce::FileChooser> ("Carpeta para guardar el WAV", juce::File::getSpecialLocation (juce::File::userMusicDirectory));
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                          [this] (const juce::FileChooser& c) { if (c.getResult().isDirectory()) proc.exportWav (c.getResult()); });
}

OrdEditor::OrdEditor (OrdProcessor& p) : AudioProcessorEditor (p), face (p)
{
    addAndMakeVisible (face);
    setResizable (true, true);
    setResizeLimits (768, 512, 1536, 1024);
    getConstrainer()->setFixedAspectRatio (1.5);
    setSize (1152, 768);
}
void OrdEditor::resized() { face.setTransform (juce::AffineTransform::scale ((float) getWidth() / 1536.0f)); }
