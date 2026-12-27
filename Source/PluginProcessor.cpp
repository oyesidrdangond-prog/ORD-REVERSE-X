#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

static APVTS::ParameterLayout makeLayout()
{
    APVTS::ParameterLayout p;
    auto f = [&] (const char* id, const char* name, float lo, float hi, float def, float mid = 0)
    {
        juce::NormalisableRange<float> r (lo, hi);
        if (mid > 0) r.setSkewForCentre (mid);
        p.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, r, def));
    };
    auto b = [&] (const char* id, const char* name, bool def)
    { p.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def)); };
    auto c = [&] (const char* id, const char* name, juce::StringArray items, int def)
    { p.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, items, def)); };

    f ("revAmount", "Reverse Amount", 0, 1, 1);        f ("revLength", "Reverse Length (s)", 0.1f, 8, 1.5f, 1.5f);
    f ("revSpeed", "Reverse Speed", 0.25f, 2, 1, 1);   f ("fadeIn", "Fade In", 0, 1, 0.05f);
    f ("fadeOut", "Fade Out", 0, 0.5f, 0.01f);         f ("threshold", "Threshold (dB)", -70, 0, -40);
    b ("auto", "Auto Reverse", true);
    b ("ghost", "Ghost", false);                       f ("ghostDepth", "Ghost Depth", 0, 1, 0.6f);
    f ("ghostMod", "Ghost Modulation", 0, 1, 0.3f);
    f ("rvAmount", "Reverb Amount", 0, 1, 0.7f);       f ("rvSize", "Reverb Size", 0, 1, 0.6f);
    f ("rvDecay", "Reverb Decay (s)", 0.2f, 10, 2.5f, 2.5f); f ("rvPre", "Reverb Pre-Delay (ms)", 0, 200, 10);
    f ("rvDamp", "Reverb Damping", 0, 1, 0.4f);        f ("rvWidth", "Reverb Width", 0, 1, 1);
    f ("rvMix", "Reverb Mix", 0, 1, 0.5f);             c ("rvRoute", "Reverb Route", { "PRE REVERSE", "POST REVERSE", "BOTH" }, 0);
    b ("dlSync", "Delay Sync", true);                  c ("dlDiv", "Delay Division", { "1/1", "1/2", "1/4", "1/8", "1/16" }, 2);
    c ("dlFeel", "Delay Feel", { "Normal", "Dotted", "Triplet" }, 0);
    f ("dlMs", "Delay Time (ms)", 1, 2000, 500, 350);  f ("dlFeedback", "Delay Feedback", 0, 0.95f, 0.35f);
    f ("dlMix", "Delay Mix", 0, 1, 0.4f);              f ("dlWidth", "Delay Width", 0, 1, 1);
    f ("dlAmount", "Delay Amount", 0, 1, 1);           f ("dlFilter", "Delay Filter (Hz)", 300, 18000, 6000, 3000);
    c ("dlMode", "Delay Mode", { "Stereo", "Ping Pong", "Mono", "Reverse Delay", "Multi Tap" }, 0);
    c ("dlRoute", "Delay Route", { "PRE REVERSE", "POST REVERSE", "BOTH" }, 1);
    f ("drive", "Drive", 0, 1, 0.35f);                 f ("tone", "Tone", 0, 1, 0.5f);
    f ("distMix", "Distortion Mix", 0, 1, 0.4f);       c ("distMode", "Distortion Mode", { "Tube", "Tape", "Overdrive", "Fuzz", "Hard Clip" }, 0);
    f ("wetDry", "Wet / Dry", 0, 1, 1);                f ("gain", "Output Gain (dB)", -24, 12, 0);
    return p;
}

OrdProcessor::OrdProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      juce::Thread ("ORD render"), apvts (*this, nullptr, "ORD", makeLayout())
{
    for (auto* p : getParameters())
        if (auto* id = dynamic_cast<juce::AudioProcessorParameterWithID*> (p))
            apvts.addParameterListener (id->paramID, this);
    startThread();
}

OrdProcessor::~OrdProcessor() { stopThread (4000); }

void OrdProcessor::parameterChanged (const juce::String& id, float)
{
    // Puede llegar desde el hilo de audio: solo marca; el hilo de render sondea.
    if (id != "gain" && (param ("auto") > 0.5f)) dirty = true;
}

void OrdProcessor::prepareToPlay (double sr, int)
{
    {
        const juce::SpinLock::ScopedLockType l (captureLock);
        recording = false; armed = false; captureReady = false;
        hostRate = sr;
        capture.setSize (2, (int) (sr * 30.0));
        captured = 0;
    }
    gain.reset (sr, 0.02);
    requestRender();
}

bool OrdProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == l.getMainInputChannelSet() && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void OrdProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buf.getNumSamples(), ch = buf.getNumChannels();
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto t = pos->getBpm())
                if (std::abs (*t - bpm.load()) > 0.01) { bpm = *t; if (param ("dlSync") > 0.5f && param ("auto") > 0.5f) dirty = true; }

    for (const auto m : midi)
        if (m.getMessage().isNoteOn()) { restart = true; playing = true; }

    {
        const juce::SpinLock::ScopedTryLockType l (captureLock);
        if (l.isLocked() && (recording || armed) && ch > 0)
        {
            int start = 0;
            if (armed && ! recording) // ARM: empieza a grabar en el primer ataque
            {
                const float t = ord::dbToGain (param ("threshold"));
                while (start < n && std::abs (buf.getSample (0, start)) < t && std::abs (buf.getSample (ch - 1, start)) < t) ++start;
                if (start < n) { captured = 0; recording = true; armed = false; }
            }
            if (recording)
            {
                const int at = captured.load(), len = std::min (n - start, capture.getNumSamples() - at);
                capture.copyFrom (0, at, buf, 0, start, len);
                capture.copyFrom (1, at, buf, ch - 1, start, len);
                captured = at + len;
                if (at + len >= capture.getNumSamples()) { recording = false; captureReady = true; }
            }
        }
    }

    gain.setTargetValue (ord::dbToGain (param ("gain")));
    {
        const juce::SpinLock::ScopedTryLockType l (playLock);
        if (l.isLocked() && restart.exchange (false)) playPos = 0;
        for (int i = 0; i < n; ++i)
        {
            float wl = 0, wr = 0;
            if (l.isLocked() && playing && playback != nullptr)
            {
                if (playPos < playback->size()) { wl = playback->l[playPos]; wr = playback->r[playPos]; ++playPos; }
                else playing = false;
            }
            const float g = gain.getNextValue();
            if (ch == 1) buf.setSample (0, i, (buf.getSample (0, i) + 0.5f * (wl + wr)) * g);
            else if (ch > 1) { buf.setSample (0, i, (buf.getSample (0, i) + wl) * g); buf.setSample (1, i, (buf.getSample (1, i) + wr) * g); }
        }
    }
    if (ch > 0)
    {
        levelL = std::max (buf.getMagnitude (0, 0, n), levelL.load() * 0.9f);
        levelR = std::max (buf.getMagnitude (ch - 1, 0, n), levelR.load() * 0.9f);
    }
}

void OrdProcessor::toggleRecord()
{
    if (recording) { { const juce::SpinLock::ScopedLockType l (captureLock); recording = false; } captureReady = true; notify(); return; }
    if (armed) { armed = false; return; }
    const juce::SpinLock::ScopedLockType l (captureLock);
    playing = false; captured = 0; recording = true;
}

void OrdProcessor::togglePlay()
{
    if (playing) { playing = false; return; }
    restart = true; playing = true;
}

ord::Settings OrdProcessor::settings() const
{
    ord::Settings s;
    s.revAmount = param ("revAmount"); s.revLength = param ("revLength"); s.revSpeed = param ("revSpeed");
    s.fadeIn = param ("fadeIn"); s.fadeOut = param ("fadeOut"); s.thresholdDb = param ("threshold");
    s.ghost = param ("ghost") > 0.5f; s.ghostDepth = param ("ghostDepth"); s.ghostMod = param ("ghostMod");
    s.rvAmount = param ("rvAmount"); s.rvSize = param ("rvSize"); s.rvDecay = param ("rvDecay"); s.rvPreDelayMs = param ("rvPre");
    s.rvDamp = param ("rvDamp"); s.rvWidth = param ("rvWidth"); s.rvMix = param ("rvMix"); s.rvRoute = (int) param ("rvRoute");
    if (param ("dlSync") > 0.5f)
    {
        const float beats[] = { 4.0f, 2.0f, 1.0f, 0.5f, 0.25f }, feel[] = { 1.0f, 1.5f, 2.0f / 3.0f };
        s.dlTimeMs = (float) (60000.0 / std::max (20.0, bpm.load())) * beats[(int) param ("dlDiv")] * feel[(int) param ("dlFeel")];
    }
    else s.dlTimeMs = param ("dlMs");
    s.dlFeedback = param ("dlFeedback"); s.dlMix = param ("dlMix"); s.dlWidth = param ("dlWidth"); s.dlAmount = param ("dlAmount");
    s.dlFilterHz = param ("dlFilter"); s.dlMode = (int) param ("dlMode"); s.dlRoute = (int) param ("dlRoute");
    s.drive = param ("drive"); s.tone = param ("tone"); s.distMix = param ("distMix"); s.distMode = (int) param ("distMode");
    s.wetDry = param ("wetDry");
    return s;
}

void OrdProcessor::run()
{
    while (! threadShouldExit())
    {
        wait (60);
        bool fresh = false;
        if (captureReady.exchange (false))
        {
            const juce::ScopedLock d (dataLock);
            const juce::SpinLock::ScopedLockType l (captureLock);
            const int len = captured;
            source.l.assign (capture.getReadPointer (0), capture.getReadPointer (0) + len);
            source.r.assign (capture.getReadPointer (1), capture.getReadPointer (1) + len);
            sourceRate = hostRate;
            fresh = true; ++version;
            result = nullptr; // nunca reproducir el resultado de la toma anterior
            const juce::SpinLock::ScopedLockType pl (playLock);
            playing = false; playback.reset();
        }
        if (! (dirty.exchange (false) || (fresh && param ("auto") > 0.5f))) continue;
        wait (40); // agrupa los cambios mientras se gira una perilla
        ord::Audio src; double rate;
        { const juce::ScopedLock d (dataLock); src = source; rate = sourceRate; }
        if (src.size() == 0) continue;
        auto r = std::make_shared<const ord::Result> (ord::render (src, rate, settings()));
        std::shared_ptr<const ord::Audio> play = std::make_shared<const ord::Audio> (ord::resample (r->audio, rate / hostRate));
        { const juce::ScopedLock d (dataLock); result = r; }
        { const juce::SpinLock::ScopedLockType l (playLock); playback.swap (play); } // el antiguo se libera fuera del audio
        ++version;
    }
}

ord::Audio OrdProcessor::getSource() const { const juce::ScopedLock d (dataLock); return source; }
std::shared_ptr<const ord::Result> OrdProcessor::getResult() const { const juce::ScopedLock d (dataLock); return result; }

static bool writeAudio (juce::AudioFormat& fmt, std::unique_ptr<juce::OutputStream> os, const ord::Audio& a, double sr)
{
    auto w = fmt.createWriterFor (os, juce::AudioFormatWriterOptions{}.withSampleRate (sr).withNumChannels (2).withBitsPerSample (24));
    if (w == nullptr) return false;
    const float* chans[] = { a.l.data(), a.r.data() };
    return w->writeFromFloatArrays (chans, 2, (int) a.size());
}

juce::File OrdProcessor::exportWav (const juce::File& folder) const
{
    const auto r = getResult();
    if (r == nullptr || r->audio.size() == 0) return {};
    folder.createDirectory();
    const auto file = folder.getNonexistentChildFile ("ORD REVERSE X", ".wav");
    juce::WavAudioFormat wav;
    return writeAudio (wav, file.createOutputStream(), r->audio, sourceRate) ? file : juce::File();
}

void OrdProcessor::getStateInformation (juce::MemoryBlock& data)
{
    auto state = apvts.copyState();
    const auto src = getSource();
    state.removeProperty ("audio", nullptr);
    if (src.size() > 0) // el fragmento grabado se guarda dentro del proyecto
    {
        juce::MemoryBlock flac;
        juce::FlacAudioFormat fmt;
        if (writeAudio (fmt, std::make_unique<juce::MemoryOutputStream> (flac, false), src, sourceRate))
            state.setProperty ("audio", flac.toBase64Encoding(), nullptr);
    }
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, data);
}

void OrdProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto state = juce::ValueTree::fromXml (*xml);
    const auto b64 = state.getProperty ("audio").toString();
    state.removeProperty ("audio", nullptr);
    apvts.replaceState (state);
    juce::MemoryBlock flac;
    if (b64.isNotEmpty() && flac.fromBase64Encoding (b64))
    {
        juce::FlacAudioFormat fmt;
        std::unique_ptr<juce::AudioFormatReader> rd (fmt.createReaderFor (new juce::MemoryInputStream (flac, false), true));
        if (rd != nullptr)
        {
            juce::AudioBuffer<float> b (2, (int) rd->lengthInSamples);
            rd->read (&b, 0, b.getNumSamples(), 0, true, true);
            const juce::ScopedLock d (dataLock);
            source.l.assign (b.getReadPointer (0), b.getReadPointer (0) + b.getNumSamples());
            source.r.assign (b.getReadPointer (1), b.getReadPointer (1) + b.getNumSamples());
            sourceRate = rd->sampleRate; ++version;
        }
    }
    requestRender();
}

juce::AudioProcessorEditor* OrdProcessor::createEditor() { return new OrdEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new OrdProcessor(); }
