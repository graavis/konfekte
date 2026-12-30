#include "Processor.h"
#include "Editor.h"

const DrumParam drumParams[numDrumParams] = {
    { "len", "Length", "cut the tail", 1, 0, 1, 0 }, { "pitch", "Pitch", "", 0, -12, 12, 0 }, { "att", "Attack", "softer hit", 0, 0, 1, 0 }, { "tone", "Tone", "dark, bright", 0, -1, 1, 0 }, { "body", "Body", "thin, fat", 0, -1, 1, 0 },
    { "vol", "Volume", "", .7f, 0, 1, 1 }, { "pan", "Pan", "", 0, -1, 1, 1 }, { "rev", "Reverb", "just this one", 0, 0, 1, 1 }, { "dyn", "Dynamics", "soft vs loud", .5f, 0, 1, 1 }, { "time", "Timing", "early, late", 0, -30, 30, 1 },
    { "drunk", "Drunk", "random pitch", 0, 0, 1, 2 }, { "stut", "Stutter", "repeats", 0, 0, 4, 2 }, { "dive", "Dive", "pitch falls", 0, 0, 1, 2 }, { "crush", "Crunch", "broken digital", 0, 0, 1, 2 }, { "back", "Backwards", "", 0, 0, 1, 2 } };
const FxParam fxParams[numFx] = { { "loud", "Loud", "louder, tighter", loudDef }, { "sparkle", "Sparkle", "brighter top", sparkleDef }, { "night", "Nightcore", "everything higher", 0 }, { "crush", "Crush", "crunchy digital", 0 },
                                  { "pump", "Pump", "ducks to the kick", 0 }, { "space", "Space", "reverb", 0 }, { "chop", "Chop", "shorter tails", 0 }, { "alive", "Alive", "human timing", 0 } };

juce::AudioProcessor::BusesProperties KonfekteProcessor::buses()
{
    auto b = BusesProperties().withOutput ("Main", juce::AudioChannelSet::stereo(), true);
    for (int i = 1; i < numPairs; ++i) b = b.withOutput ("Out " + juce::String (i * 2 + 1) + "-" + juce::String (i * 2 + 2), juce::AudioChannelSet::stereo(), true);
    return b;
}

KonfekteProcessor::KonfekteProcessor() : AudioProcessor (buses())
{
    juce::StringArray kits, pairs; for (int k = 0; k < numKits; ++k) kits.add (kitName (k));
    for (int i = 0; i < numPairs; ++i) pairs.add (juce::String (i * 2 + 1) + "-" + juce::String (i * 2 + 2));
    const int first = juce::jlimit (0, numKits - 1, library->settings.getIntValue ("first", 0));
    auto add = [this] (auto* p) { addParameter (p); p->addListener (this); return p; };
    auto id = [] (const juce::String& s) { return juce::ParameterID (s, 1); };
    for (int i = 0; i < numFx; ++i)
        fx[(size_t) i] = add (new juce::AudioParameterFloat (id (fxParams[i].id), fxParams[i].name, { 0.f, 1.f }, fxParams[i].def,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100)); }).withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue() / 100; })));
    juce::StringArray loops; for (int i = 0; i < numLoops; ++i) loops.add (loopName (i));
    chaos = add (new juce::AudioParameterFloat (id ("chaos"), "Chaos", { 0.f, 1.f }, 0.f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100)); }).withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue() / 100; })));
    loop = add (new juce::AudioParameterChoice (id ("loop"), "Break loop", loops, 0));
    for (int d = 0; d < numDrums; ++d)
    {
        kit[(size_t) d] = add (new juce::AudioParameterChoice (id (drumId (d) + "_kit"), drumName (d) + " from", kits, first));
        for (int i = 0; i < numDrumParams; ++i)
        {
            const auto& q = drumParams[i]; const auto pid = id (drumId (d) + "_" + q.id); const auto name = drumName (d) + " " + q.name;
            if (i == dBack) { dp[(size_t) d][(size_t) i] = add (new juce::AudioParameterBool (pid, name, false)); continue; }
            const bool whole = i == dPitch || i == dStutter; const float scale = whole || i == dTime ? 1.f : 100.f;
            dp[(size_t) d][(size_t) i] = add (new juce::AudioParameterFloat (pid, name, { q.min, q.max, whole ? 1.f : 0.f }, q.def,
                juce::AudioParameterFloatAttributes().withLabel (i == dPitch ? "st" : i == dTime ? "ms" : "")
                    .withStringFromValueFunction ([scale] (float v, int) { return juce::String (juce::roundToInt (v * scale)); }).withValueFromStringFunction ([scale] (const juce::String& s) { return s.getFloatValue() / scale; })));
        }
        for (auto& k : sounds[(size_t) d]) for (int i = 0; i < numSoundParams; ++i) k[(size_t) i] = drumParams[i].def;
        soundKit[(size_t) d] = first;
    }
    const auto fixed = juce::AudioParameterChoiceAttributes().withAutomatable (false);
    for (int d = 0; d <= numDrums; ++d) out[(size_t) d] = add (new juce::AudioParameterChoice (id (d < numDrums ? drumId (d) + "_out" : juce::String ("verb_out")), (d < numDrums ? drumName (d) : juce::String ("Reverb")) + " output", pairs, d + 1, fixed));
    multi = add (new juce::AudioParameterBool (id ("multi"), "Multi-output", false, juce::AudioParameterBoolAttributes().withAutomatable (false)));
    clean = add (new juce::AudioParameterBool (id ("clean"), "Send drums clean", false, juce::AudioParameterBoolAttributes().withAutomatable (false)));
    choke = add (new juce::AudioParameterBool (id ("choke"), "Closed hat cuts open hat", true, juce::AudioParameterBoolAttributes().withAutomatable (false)));
    feel = add (new juce::AudioParameterChoice (id ("feel"), "Keyboard feel", { "Light touch", "Normal", "Heavy touch", "Always full" }, 1, fixed));

    current = "k" + juce::String (first);
    for (size_t i = 0; i < library->families.size(); ++i) if (library->families[i].name == "Idol Sprint") family = (int) i;
    engine.core.setBank (library->bank());
    library->addChangeListener (this);
}

KonfekteProcessor::~KonfekteProcessor() { cancelPendingUpdate(); library->removeChangeListener (this); }

bool KonfekteProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    if (l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo()) return false;
    for (int i = 1; i < l.outputBuses.size(); ++i) if (! l.outputBuses[i].isDisabled() && l.outputBuses[i] != juce::AudioChannelSet::stereo()) return false;
    return true;
}

void KonfekteProcessor::prepareToPlay (double rate, int)
{
    { const juce::SpinLock::ScopedLockType sl (engineLock); engine.core.prepare (rate); }
    updateLatency();
}

EngineSettings KonfekteProcessor::settings() const
{
    EngineSettings s;
    for (int i = 0; i < numFx; ++i) s.fx[(size_t) i] = get (fx[(size_t) i]);
    const bool m = multi->get();
    for (size_t d = 0; d < numDrums; ++d)
    {
        auto& q = s.drum[d]; auto v = [&] (int i) { return get (dp[d][(size_t) i]); };
        q = { kit[d]->getIndex(), m ? out[d]->getIndex() : 0, v (dVol), v (dPan), v (dRev), v (dDyn), v (dTime), v (dDrunk), v (dStutter), v (dDive), v (dCrunch), v (dBack) > .5f, v (dLen), v (dPitch), v (dAttack), v (dTone), v (dBody) };
    }
    s.verbPair = m ? out[numDrums]->getIndex() : 0; s.clean = m && clean->get(); s.hatChoke = choke->get();
    return s;
}

void KonfekteProcessor::processBlock (juce::AudioBuffer<float>& audio, juce::MidiBuffer& midiIn)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = audio.getNumSamples();
    const juce::SpinLock::ScopedTryLockType sl (engineLock);
    if (! sl.isLocked()) { audio.clear(); return; }
    auto& e = engine.core;

    double ppq = 0, bar = 0; bool rolling = false;
    if (auto* head = getPlayHead())
        if (auto p = head->getPosition())
        {
            if (auto b = p->getBpm()) lastHostBpm = *b;
            rolling = p->getIsPlaying();
            if (auto q = p->getPpqPosition()) ppq = *q; else rolling = false;
            if (auto q = p->getPpqPositionOfLastBarStart()) bar = *q;
        }
    if (const int c = command.load(); c != seen)
    {
        seen = c;
        const auto* b = isWanted.load() ? playingBlock.get() : nullptr;
        e.play (b, b != nullptr && rolling && followHost ? std::fmod (juce::jmax (0., ppq - bar) * 96, (double) b->length) : 0, true);     // falls in with the song
    }
    for (int k = tapFifo.getNumReady(); --k >= 0;)
    {
        const auto r = tapFifo.read (1); const auto& t = taps[(size_t) (r.blockSize1 > 0 ? r.startIndex1 : r.startIndex2)];
        e.hit (t.slot, t.vel, (int) (t.delay * getSampleRate()));
    }
    const int touch = feel->getIndex();
    for (const auto m : midiIn)
    {
        const auto msg = m.getMessage();
        if (msg.isAllSoundOff()) { e.reset(); continue; }
        if (! msg.isNoteOn()) continue;
        const int slot = slotForNote (msg.getNoteNumber()); if (slot < 0) continue;
        const float v = msg.getFloatVelocity();
        e.hit (slot, touch == 0 ? std::pow (v, .6f) : touch == 2 ? std::pow (v, 1.6f) : touch == 3 ? 1.f : v, m.samplePosition);
    }
    float* pairs[numPairs * 2] {};
    for (int i = 0; i < juce::jmin (numPairs, getBusCount (false)); ++i)
        if (auto* bus = getBus (false, i); bus->isEnabled() && bus->getNumberOfChannels() == 2)
            for (int c = 0; c < 2; ++c) pairs[i * 2 + c] = audio.getWritePointer (getChannelIndexInProcessBlockBuffer (false, i, c));
    if (pairs[0] == nullptr) { audio.clear(); return; }
    const double bpm = followHost && lastHostBpm > 0 ? lastHostBpm.load() : playBpm.load();
    e.process (pairs, n, settings(), bpm * 96 / 60 / getSampleRate(), latency.load());
    engine.isRunning = e.playing() != nullptr;
    engine.progress = e.playing() != nullptr ? (float) (e.position() / e.playing()->length) : 0.f;
}

// ---------- parameters ----------
void KonfekteProcessor::set (juce::RangedAudioParameter* p, float plain)
{
    const float v = p->convertTo0to1 (plain); if (std::abs (v - p->getValue()) < 1e-7f) return;
    p->beginChangeGesture(); p->setValueNotifyingHost (v); p->endChangeGesture();
}

void KonfekteProcessor::parameterValueChanged (int, float) { ++version; if (! restoring) triggerAsyncUpdate(); }
void KonfekteProcessor::handleAsyncUpdate() { syncSounds(); updateLatency(); refreshBlock(); }

// Each kit's drum remembers its own Length, Pitch, Attack, Tone and Body.
void KonfekteProcessor::syncSounds()
{
    for (size_t d = 0; d < numDrums; ++d)
    {
        const int now = kit[d]->getIndex(), old = soundKit[d];
        for (size_t i = 0; i < numSoundParams; ++i) if (now == old) sounds[d][(size_t) now][i] = get (dp[d][i]);
        if (now == old) continue;
        soundKit[d] = now;
        for (size_t i = 0; i < numSoundParams; ++i) set (dp[d][i], sounds[d][(size_t) now][i]);
    }
}

void KonfekteProcessor::updateLatency()
{
    bool early = false; for (auto& d : dp) early = early || get (d[dTime]) < -.01f;     // playing a drum early means everything else waits
    const int l = early ? (int) std::ceil (.03 * getSampleRate()) : 0;
    if (l != latency.load() || l != getLatencySamples()) { latency = l; setLatencySamples (l); }
}

void KonfekteProcessor::changeListenerCallback (juce::ChangeBroadcaster*)
{
    auto b = library->bank();
    { const juce::SpinLock::ScopedLockType sl (engineLock); engine.core.swapBank (b); }
    ++version;                                                                            // b, now the old bank, is let go here and not on the audio thread
}

// ---------- kits ----------
juce::String KonfekteProcessor::title (const juce::String& id) const
{
    if (id == "mix") return "Your mix";
    const int i = id.substring (1).getIntValue();
    if (id[0] == 'k') return kitName (juce::jlimit (0, numKits - 1, i));
    return i < (int) library->saved.size() ? library->saved[(size_t) i].name : juce::String ("Your kit");
}
juce::StringArray KonfekteProcessor::presets() const
{
    juce::StringArray a; for (int i = 0; i < numKits; ++i) a.add ("k" + juce::String (i));
    for (size_t i = 0; i < library->saved.size(); ++i) a.add ("m" + juce::String (i));
    if (mix.name.isNotEmpty()) a.add ("mix");
    return a;
}
static Preset factoryPreset (int k) { Preset p; p.kit.fill (k); for (size_t i = 0; i < numFx; ++i) p.fx[i] = fxParams[i].def; return p; }

Preset KonfekteProcessor::snapshot() const
{
    Preset p; p.hasMix = true;
    for (size_t d = 0; d < numDrums; ++d) { p.kit[d] = kit[d]->getIndex(); for (size_t i = 0; i < 10; ++i) p.mix[d][i] = get (dp[d][i + numSoundParams]); }
    for (size_t i = 0; i < numFx; ++i) p.fx[i] = get (fx[i]);
    return p;
}
void KonfekteProcessor::applyPreset (const Preset& p, bool respectLocks)
{
    syncSounds();
    for (size_t d = 0; d < numDrums; ++d)
    {
        if (respectLocks && locked[d]) continue;
        set (kit[d], (float) p.kit[d]);
        if (p.hasMix) for (size_t i = 0; i < 10; ++i) set (dp[d][i + numSoundParams], p.mix[d][i]);
    }
    for (size_t i = 0; i < numFx; ++i) set (fx[i], p.fx[i]);
    syncSounds(); ++version;
}
void KonfekteProcessor::load (const juce::String& id, bool hear)
{
    if (current == "mix") { auto n = mix.name; mix = snapshot(); mix.name = n; }
    const int i = id.substring (1).getIntValue();
    if (id == "mix") applyPreset (mix, true);
    else if (id[0] == 'k') applyPreset (factoryPreset (i), true);
    else if (i < (int) library->saved.size()) applyPreset (library->saved[(size_t) i], true);
    else return;
    current = id; if (hear && ! isPlaying()) taste();
}
void KonfekteProcessor::step (int by)
{
    auto l = presets(); const int i = l.indexOf (current);
    load (l[((i < 0 ? 0 : i) + by + l.size()) % l.size()], library->settings.getBoolValue ("taste", true));
}
void KonfekteProcessor::touched()
{
    if (current != "mix") { const auto from = title(); mix = snapshot(); mix.name = from; current = "mix"; }
    ++version;
}
void KonfekteProcessor::setKit (int d, int k)
{
    k = (k + numKits) % numKits;
    if (kit[(size_t) d]->getIndex() != k) { syncSounds(); set (kit[(size_t) d], (float) k); syncSounds(); touched(); }
    if (! isPlaying()) tap (d);
}
void KonfekteProcessor::dice()
{
    syncSounds(); auto& r = juce::Random::getSystemRandom();
    for (size_t d = 0; d < numDrums; ++d) if (! locked[d]) set (kit[d], (float) r.nextInt (numKits));
    syncSounds(); touched(); if (! isPlaying()) taste();
}
void KonfekteProcessor::resetFx() { for (size_t i = 0; i < numFx; ++i) set (fx[i], fxParams[i].def); touched(); }
void KonfekteProcessor::resetDrum (int d)
{
    for (size_t i = 0; i < numDrumParams; ++i) set (dp[(size_t) d][i], drumParams[i].def);
    syncSounds(); if (! isPlaying()) tap (d);
}
void KonfekteProcessor::saveMix (juce::String name)
{
    auto p = snapshot(); p.name = name.trim().isNotEmpty() ? name.trim() : "My kit " + juce::String ((int) library->saved.size() + 1);
    library->saved.push_back (p); library->savePresets();
    mix = {}; current = "m" + juce::String ((int) library->saved.size() - 1); ++version;
}
int KonfekteProcessor::kept() const
{
    if (current == "mix") return 0;
    const int i = current.substring (1).getIntValue(); int n = 0;
    if (current[0] == 'm' && i >= (int) library->saved.size()) return 0;
    const auto p = current[0] == 'k' ? factoryPreset (i) : library->saved[(size_t) i];
    for (size_t d = 0; d < numDrums; ++d) n += p.kit[d] != kit[d]->getIndex();
    return n;
}

// ---------- hearing things ----------
void KonfekteProcessor::push (int slot, float vel, float seconds)
{
    const auto w = tapFifo.write (1); if (w.blockSize1 + w.blockSize2 > 0) taps[(size_t) (w.blockSize1 > 0 ? w.startIndex1 : w.startIndex2)] = { slot, vel, seconds };
}
void KonfekteProcessor::tap (int d)
{
    switch (d)
    {
        case kick: push (sKick, .95f, 0); break;
        case snare: push (sSnare, .95f, 0); break;
        case clap: push (sClap, .95f, 0); break;
        case hat: push (sHat, .95f, 0); break;
        case openHat: push (sOpen, .95f, 0); break;
        case tom: push (sTomHigh, .95f, 0); push (sTomMid, .95f, .18f); push (sTomLow, .95f, .36f); break;
        case cym: push (sCrash, .95f, 0); push (sRide, .95f, .9f); break;
        case perc: for (int i = 0; i < 4; ++i) push (sPerc1 + i, .95f, (float) i * .16f); break;
        case glitch: for (int i = 0; i < 4; ++i) push (sGlitch1 + i, .95f, (float) i * .22f); break;
        default: { const int s[] = { sBreakKick, sBreakHat, sBreakSnare, sBreakHat, sBreakKick, sBreakKick, sBreakSnare, sBreakOpen }; for (int i = 0; i < 8; ++i) push (s[i], .95f, (float) i * .17f); }
    }
}
void KonfekteProcessor::taste() { push (sKick, .95f, 0); push (sHat, .95f, .17f); push (sSnare, .95f, .34f); push (sClap, .95f, .34f); push (sPerc1, .95f, .51f); }

const Block* KonfekteProcessor::block (int s, int v) const
{
    const auto& p = library->families[(size_t) family].parts[(size_t) s];
    return v >= 0 && v < (int) p.size() ? &p[(size_t) v] : nullptr;
}
Block KonfekteProcessor::made (int s, int v) const
{
    const auto* b = block (s, v);
    return b == nullptr ? Block() : remix (*b, loop->getIndex(), get (chaos), chaosSeed * 7919 + family * 131 + s * 17 + v);
}
void KonfekteProcessor::newChaos() { ++chaosSeed; if (get (chaos) < .05f) set (chaos, .5f); refreshBlock(); ++version; }
void KonfekteProcessor::refreshBlock()                                  // the groove goes on from where it is, with the new hits
{
    if (! isWanted) return;
    const Made now { family, section, variation, loop->getIndex(), chaosSeed, get (chaos) }; if (now == playingAs) return;
    auto next = std::make_shared<const Block> (made (section, variation)); playingAs = now;
    const juce::SpinLock::ScopedLockType sl (engineLock); playingBlock.swap (next); engine.core.change (playingBlock.get());
}
double KonfekteProcessor::grooveBpm() const
{
    const bool host = library->settings.getValue ("tempo", "host") == "host" && lastHostBpm > 0;
    return host ? lastHostBpm.load() : library->families[(size_t) family].bpm;
}
void KonfekteProcessor::startGroove()
{
    auto* b = block (section, variation); if (b == nullptr) { section = 1; variation = 0; b = block (1, 0); }
    if (b == nullptr) return;
    followHost = library->settings.getValue ("tempo", "host") == "host"; playBpm = library->families[(size_t) family].bpm;
    auto next = std::make_shared<const Block> (made (section, variation)); playingAs = { family, section, variation, loop->getIndex(), chaosSeed, get (chaos) };
    { const juce::SpinLock::ScopedLockType sl (engineLock); engine.core.stop(); playingBlock.swap (next); }
    isWanted = true; ++command; engine.isRunning = true; ++version;
}
void KonfekteProcessor::stopGroove() { isWanted = false; ++command; engine.isRunning = false; ++version; }

// ---------- dragging into the DAW ----------
juce::MemoryBlock KonfekteProcessor::midi (int s, int v) const
{
    const auto& f = library->families[(size_t) family]; const auto mine = made (s, v); const auto* b = &mine; juce::MemoryOutputStream t;
    auto var = [&t] (int n) { juce::uint8 o[4]; int k = 0; do { o[k++] = (juce::uint8) (n & 127); n >>= 7; } while (n > 0); while (--k >= 0) t.writeByte ((char) (o[k] | (k > 0 ? 128 : 0))); };
    const auto name = f.name + " " + sectionNames[s] + " " + juce::String (v + 1);
    const int us = juce::roundToInt (6e7 / f.bpm);
    t.writeByte (0); t.writeByte ((char) 0xff); t.writeByte (3); var ((int) name.getNumBytesAsUTF8()); t.write (name.toRawUTF8(), name.getNumBytesAsUTF8());
    for (int x : { 0, 0xff, 0x58, 4, f.beats, f.unit == 8 ? 3 : 2, f.unit == 8 ? 36 : 24, 8 }) t.writeByte ((char) x);
    if (library->settings.getValue ("tempo", "host") == "own") for (int x : { 0, 0xff, 0x51, 3, us >> 16, us >> 8 & 255, us & 255 }) t.writeByte ((char) x);
    struct Ev { int at, on, note, vel; }; std::vector<Ev> ev;
    for (auto& n : b->notes) { ev.push_back ({ n.tick, 1, n.note, n.vel }); ev.push_back ({ juce::jmin (b->length, n.tick + 11), 0, n.note, 0 }); }
    std::stable_sort (ev.begin(), ev.end(), [] (auto& x, auto& y) { return x.at != y.at ? x.at < y.at : x.on < y.on; });
    int at = 0; for (auto& e : ev) { var (e.at - at); at = e.at; t.writeByte ((char) (e.on ? 0x99 : 0x89)); t.writeByte ((char) e.note); t.writeByte ((char) e.vel); }
    var (b->length - at); for (int x : { 0xff, 0x2f, 0 }) t.writeByte ((char) x);
    juce::MemoryBlock m; juce::MemoryOutputStream o (m, false);
    o.write ("MThd", 4); o.writeIntBigEndian (6); o.writeShortBigEndian (0); o.writeShortBigEndian (1); o.writeShortBigEndian (96);
    o.write ("MTrk", 4); o.writeIntBigEndian ((int) t.getDataSize()); o.write (t.getData(), t.getDataSize()); o.flush();
    return m;
}

juce::File KonfekteProcessor::writeBlock (int s, int v)
{
    if (block (s, v) == nullptr) return {};
    const auto mine = made (s, v); const auto* b = &mine; const auto& f = library->families[(size_t) family]; const bool audio = library->settings.getValue ("drag", "midi") == "audio";
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Konfekte"); dir.createDirectory();
    const double bpm = grooveBpm();
    auto file = dir.getChildFile (juce::File::createLegalFileName ("Konfekte " + f.name + " " + sectionNames[s] + " " + juce::String (v + 1) + (audio ? " " + juce::String (juce::roundToInt (bpm)) + "bpm.wav" : juce::String (".mid"))));
    if (! audio) { const auto m = midi (s, v); return file.replaceWithData (m.getData(), m.getSize()) ? file : juce::File(); }

    const double rate = getSampleRate() > 0 ? getSampleRate() : 44100; auto e = std::make_unique<Engine>();
    e->setBank (library->bank()); e->prepare (rate); e->play (b, 0, false);
    auto set = settings(); set.verbPair = 0; for (auto& d : set.drum) d.pair = 0;
    const int lat = latency.load(), body = (int) (b->length / 96. * 60 / bpm * rate), most = body + (int) (3 * rate);
    juce::AudioBuffer<float> buf (2, most + lat); buf.clear();
    int at = 0;
    for (; at < most + lat && (at < body + lat || ! e->silent()); at += 512)
    {
        const int n = juce::jmin (512, most + lat - at); float* o[numPairs * 2] { buf.getWritePointer (0, at), buf.getWritePointer (1, at) };
        e->process (o, n, set, bpm * 96 / 60 / rate, lat);
    }
    const int len = juce::jmin (at, most + lat) - lat;
    file.deleteFile(); juce::WavAudioFormat wav;
    std::unique_ptr<juce::OutputStream> os = file.createOutputStream(); if (os == nullptr) return {};
    auto w = wav.createWriterFor (os, juce::AudioFormatWriterOptions{}.withSampleRate (rate).withNumChannels (2).withBitsPerSample (24));
    if (w == nullptr || ! w->writeFromAudioSampleBuffer (buf, lat, len)) return {};
    return file;
}

// ---------- saving with the song ----------
void KonfekteProcessor::getStateInformation (juce::MemoryBlock& data)
{
    juce::XmlElement x ("KONFEKTE"); x.setAttribute ("version", 1);
    auto* ps = x.createNewChildElement ("PARAMS");
    for (auto* p : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p)) ps->setAttribute (r->paramID, get (r));
    for (int d = 0; d < numDrums; ++d)
        for (int k = 0; k < numKits; ++k)
        {
            const bool live = kit[(size_t) d]->getIndex() == k; juce::StringArray v; bool own = false;
            for (int i = 0; i < numSoundParams; ++i) { const float z = live && soundKit[(size_t) d] == k ? get (dp[(size_t) d][(size_t) i]) : sounds[(size_t) d][(size_t) k][(size_t) i]; v.add (juce::String (z)); own = own || std::abs (z - drumParams[i].def) > 1e-4f; }
            if (own) { auto* e = x.createNewChildElement ("SOUND"); e->setAttribute ("drum", d); e->setAttribute ("kit", k); e->setAttribute ("v", v.joinIntoString (" ")); }
        }
    x.setAttribute ("current", current); x.setAttribute ("mixFrom", mix.name);
    juce::String l; for (bool b : locked) l << (b ? "1" : "0"); x.setAttribute ("locked", l);
    x.setAttribute ("chaosSeed", chaosSeed); x.setAttribute ("groove", library->families[(size_t) family].name); x.setAttribute ("section", section); x.setAttribute ("variation", variation);
    copyXmlToBinary (x, data);
}

void KonfekteProcessor::setStateInformation (const void* data, int size)
{
    auto x = getXmlFromBinary (data, size); if (x == nullptr || ! x->hasTagName ("KONFEKTE")) return;
    restoring = true;
    if (auto* ps = x->getChildByName ("PARAMS"))
        for (auto* p : getParameters()) if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (p); r != nullptr && ps->hasAttribute (r->paramID)) r->setValueNotifyingHost (r->convertTo0to1 ((float) ps->getDoubleAttribute (r->paramID)));
    for (size_t d = 0; d < numDrums; ++d)
    {
        for (auto& k : sounds[d]) for (size_t i = 0; i < numSoundParams; ++i) k[i] = drumParams[i].def;
        soundKit[d] = kit[d]->getIndex(); for (size_t i = 0; i < numSoundParams; ++i) sounds[d][(size_t) soundKit[d]][i] = get (dp[d][i]);
        locked[d] = x->getStringAttribute ("locked")[(int) d] == '1';
    }
    for (auto* e : x->getChildWithTagNameIterator ("SOUND"))
    {
        const int d = e->getIntAttribute ("drum"), k = e->getIntAttribute ("kit"); auto v = juce::StringArray::fromTokens (e->getStringAttribute ("v"), " ", "");
        if (d >= 0 && d < numDrums && k >= 0 && k < numKits && v.size() == numSoundParams) for (int i = 0; i < numSoundParams; ++i) sounds[(size_t) d][(size_t) k][(size_t) i] = v[i].getFloatValue();
    }
    current = x->getStringAttribute ("current", "k0"); mix = snapshot(); mix.name = x->getStringAttribute ("mixFrom");
    if (current[0] == 'm' && current != "mix" && current.substring (1).getIntValue() >= (int) library->saved.size()) { current = "mix"; mix.name = "a saved kit"; }   // a friend's song, without their saved kits
    chaosSeed = x->getIntAttribute ("chaosSeed", 1);
    const auto g = x->getStringAttribute ("groove");
    for (size_t i = 0; i < library->families.size(); ++i) if (library->families[i].name == g) family = (int) i;
    section = juce::jlimit (0, 5, x->getIntAttribute ("section", 1)); variation = x->getIntAttribute ("variation");
    if (block (section, variation) == nullptr) { section = 1; variation = 0; }
    restoring = false; updateLatency(); refreshBlock(); ++version;
}

juce::AudioProcessorEditor* KonfekteProcessor::createEditor() { return new KonfekteEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new KonfekteProcessor(); }
