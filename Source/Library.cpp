#include "Library.h"
#include <BinaryData.h>
#include <thread>

static const char* const kitNames[] = { "Sparkle", "Rave Kitty", "Crunch", "Bubblegum", "Flip Phone", "Lip Gloss", "Slushie", "Tamagotchi" };
static const char* const kitInfos[] = { "Pop and shiny, with pop candy", "Rave drums with bleeps", "Blown out, with zaps", "Round and bouncy, with bubbles", "Small and digital, with keypad taps", "Smooth pop drums with clicks", "Cold and tight, with crushed ice", "Toy drums with stickers" };
static const char* const drumNames[] = { "Kick", "Snare", "Clap", "Closed hat", "Open hat", "Toms", "Cymbals", "Percussion", "Glitch", "Breakbeat" };
static const char* const drumIds[] = { "kick", "snare", "clap", "hat", "open", "tom", "cym", "perc", "glitch", "break" };
const char* const sectionNames[6] = { "Intro", "Verse", "Chorus", "Fill", "Break", "Ending" };

juce::String kitName (int k) { return U (kitNames[k]); }
juce::String kitInfo (int k) { return U (kitInfos[k]); }
juce::String drumName (int d) { return drumNames[d]; }
juce::String drumId (int d) { return drumIds[d]; }

int slotForNote (int n)
{
    switch (n)
    {
        case 35: case 36: return sKick;
        case 38: return sSnare;
        case 40: return sSnareHigh;
        case 39: return sClap;
        case 22: case 42: case 44: return sHat;
        case 26: case 46: return sOpen;
        case 41: case 43: case 45: return sTomLow;
        case 47: case 48: return sTomMid;
        case 50: return sTomHigh;
        case 49: case 52: case 55: case 57: return sCrash;
        case 51: case 53: case 59: return sRide;
        case 37: return sPerc1;
        case 54: return sPerc2;
        case 56: return sPerc3;
        case 58: return sPerc4;
        default: return n >= 60 && n <= 71 ? sPerc1 + (n - 60) : -1;
    }
}

// Which sound a file is, from its folder and its name; percussion and glitch files take turns.
static int slotForFile (int drum, const juce::String& name, int number)
{
    auto has = [&] (const char* s) { return name.containsIgnoreCase (s); };
    switch (drum)
    {
        case kick:    return sKick;
        case snare:   return sSnare;
        case clap:    return sClap;
        case hat:     return sHat;
        case openHat: return sOpen;
        case tom:     return has ("low") || has ("floor") ? sTomLow : has ("high") || has ("hi") ? sTomHigh : sTomMid;
        case cym:     return has ("ride") ? sRide : sCrash;
        case perc:    return sPerc1 + number % 4;
        case glitch:  return sGlitch1 + number % 4;
        default:      return has ("kick") ? sBreakKick : has ("open") ? sBreakOpen : has ("hat") ? sBreakHat : sBreakSnare;
    }
}

static std::shared_ptr<const Sample> decode (juce::AudioFormatReader& r)
{
    auto s = std::make_shared<Sample>();
    const int n = (int) std::min<juce::int64> (r.lengthInSamples, (juce::int64) (r.sampleRate * 12));
    if (n < 8) return {};
    s->audio.setSize (juce::jlimit (1, 2, (int) r.numChannels), n);
    r.read (&s->audio, 0, n, 0, true, true);
    s->rate = r.sampleRate;
    const float top = s->audio.getMagnitude (0, n);
    s->loudEnd = n;
    for (int i = n; --i > 400;)
        if (std::abs (s->audio.getSample (0, i)) > top * .03f) { s->loudEnd = i + 1; break; }
    return s;
}

static juce::PropertiesFile::Options options()
{
    juce::PropertiesFile::Options o;
    o.applicationName = "Konfekte"; o.filenameSuffix = "settings"; o.folderName = "Konfekte"; o.osxLibrarySubFolder = "Application Support";
   #if JUCE_LINUX
    o.folderName = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Konfekte").getFullPathName(); // ~/.config/Konfekte, not a folder in plain sight
   #endif
    o.millisecondsBeforeSaving = 500;
    return o;
}

Library::Library() : settings (options())
{
    loadGrooves();
    loadPresets();
    loadFactory();
    reloadSounds();
}

void Library::loadFactory()
{
    struct Job { int kit, slot; juce::MemoryBlock data; std::shared_ptr<const Sample> out; };
    std::vector<Job> jobs;
    juce::MemoryInputStream mem (BinaryData::factory_zip, (size_t) BinaryData::factory_zipSize, false);
    juce::ZipFile zip (mem);
    for (int i = 0; i < zip.getNumEntries(); ++i)
    {
        auto path = juce::StringArray::fromTokens (zip.getEntry (i)->filename, "/", "");
        int d = 0; while (d < numDrums && path[1] != drumIds[d]) ++d;
        const int k = path[0].getIntValue();
        if (path.size() != 3 || d == numDrums || k >= numKits) continue;
        Job j { k, slotForFile (d, path[2], path[2].getIntValue() + 3), {}, {} };
        std::unique_ptr<juce::InputStream> in (zip.createStreamForEntry (i));
        in->readIntoMemoryBlock (j.data);
        jobs.push_back (std::move (j));
    }
    std::atomic<size_t> next { 0 };
    auto work = [&]
    {
        juce::FlacAudioFormat flac;
        for (size_t i; (i = next++) < jobs.size();)
        {
            std::unique_ptr<juce::AudioFormatReader> r (flac.createReaderFor (new juce::MemoryInputStream (jobs[i].data, false), true));
            if (r) jobs[i].out = decode (*r);
        }
    };
    std::vector<std::thread> pool;
    for (int i = 0; i < juce::jlimit (1, 6, juce::SystemStats::getNumCpus()); ++i) pool.emplace_back (work);
    for (auto& t : pool) t.join();
    auto b = std::make_shared<Bank>();
    for (auto& j : jobs) if (j.out) b->kits[(size_t) j.kit][(size_t) j.slot].push_back (j.out);
    for (auto& k : b->kits)                                              // the high snare is the snare played higher, and the break is made of the kit's own drums
        for (auto [to, from] : { std::pair { sSnareHigh, sSnare }, { sBreakKick, sKick }, { sBreakSnare, sSnare }, { sBreakHat, sHat }, { sBreakOpen, sOpen } }) k[(size_t) to] = k[(size_t) from];
    factory = b;
}

juce::File Library::soundsFolder()
{
    return juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("Konfekte").getChildFile ("Sounds");
}

void Library::prepareSoundsFolder()
{
    auto root = soundsFolder();
    for (int k = 0; k < numKits; ++k)
        for (int d = 0; d < numDrums; ++d)
            root.getChildFile (kitName (k)).getChildFile (drumName (d)).createDirectory();
    root.getChildFile ("READ ME.txt").replaceWithText (
        U ("KONFEKTE: YOUR OWN SOUNDS\n\n"
           "Put a WAV, AIFF or FLAC file into a drum's folder, then press Reload in Konfekte's settings.\n"
           "It replaces that drum in that kit. Take the file out and reload to get Konfekte's own sound back.\n"
           "Several files in one folder become different takes of the same hit.\n\n"
           "The file name picks the sound in folders that hold more than one:\n"
           "Toms: \"low\", \"mid\" or \"high\"\n"
           "Cymbals: \"ride\" is the ride, anything else is the crash\n"
           "Percussion and Glitch: the first four files, in the order of their names\n"
           "Break loop: \"kick\", \"snare\", \"hat\" or \"open\"\n"), false, false, "\n");
}

void Library::reloadSounds()
{
    auto b = std::make_shared<Bank> (*factory);
    juce::AudioFormatManager formats; formats.registerBasicFormats();
    int count = 0;
    auto root = soundsFolder();
    if (root.isDirectory())
        for (int k = 0; k < numKits; ++k)
            for (int d = 0; d < numDrums; ++d)
            {
                auto files = root.getChildFile (kitName (k)).getChildFile (drumName (d)).findChildFiles (juce::File::findFiles | juce::File::ignoreHiddenFiles, false);
                if (files.isEmpty()) continue;
                files.sort();
                std::array<Bank::Takes, numSlots> own;
                int number = 0;
                for (auto& f : files)
                    if (std::unique_ptr<juce::AudioFormatReader> r { formats.createReaderFor (f) })
                        if (auto s = decode (*r)) own[(size_t) slotForFile (d, f.getFileNameWithoutExtension(), number++)].push_back (s);
                for (size_t s = 0; s < numSlots; ++s) for (auto& mine : own[s])      // as loud as the sound it replaces
                {
                    const auto& theirs = factory->kits[(size_t) k][s]; const float peak = mine->audio.getMagnitude (0, mine->audio.getNumSamples()); if (theirs.empty() || peak <= 0) continue;
                    auto copy = std::make_shared<Sample> (*mine); copy->audio.applyGain (theirs[0]->audio.getMagnitude (0, theirs[0]->audio.getNumSamples()) / peak); mine = copy;
                }
                if (d == snare) own[sSnareHigh] = own[sSnare];
                if (d == perc || d == glitch) for (int i = number; i > 0 && i < 4; ++i) { const auto first = (size_t) (d == perc ? sPerc1 : sGlitch1); own[first + (size_t) i] = own[first + (size_t) (i % number)]; }
                bool any = false;
                for (size_t s = 0; s < numSlots; ++s)
                    if (! own[s].empty()) { b->kits[(size_t) k][s] = std::move (own[s]); any = true; }
                count += any;
            }
    replaced = count;
    { const juce::ScopedLock sl (lock); current = b; }
    sendChangeMessage();
}

std::shared_ptr<const Bank> Library::bank() const { const juce::ScopedLock sl (lock); return current; }

void Library::loadGrooves()
{
    juce::MemoryInputStream in (BinaryData::grooves_bin, (size_t) BinaryData::grooves_binSize, false);
    auto byte = [&] { return (int) (juce::uint8) in.readByte(); };
    auto text = [&] { char t[256] {}; in.read (t, byte()); return U (t); };
    for (int n = byte(); --n >= 0;) groups.add (text());
    const int count = in.readShort();
    families.resize ((size_t) count);
    for (auto& f : families)
    {
        f.name = text(); f.group = byte(); f.bpm = in.readShort(); f.beats = byte(); f.unit = byte();
        for (int p = byte(); --p >= 0;)
        {
            Block b; b.section = byte(); b.bars = byte(); b.length = b.bars * f.beats * 384 / f.unit;
            const int notes = (juce::uint16) in.readShort();
            b.notes.reserve ((size_t) notes);
            for (int i = 0; i < notes; ++i) { const int t = (juce::uint16) in.readShort(); const int k = byte(), v = byte(); b.notes.push_back ({ t, (juce::uint8) k, (juce::uint8) v }); }
            f.parts[(size_t) b.section].push_back (std::move (b));
        }
    }
}

//==============================================================================
static juce::File presetFile() { return options().getDefaultFile().getSiblingFile ("My kits.xml"); }

void Library::loadPresets()
{
    if (auto xml = juce::parseXML (presetFile()))
    {
        for (auto* e : xml->getChildIterator())
        {
            Preset p; p.name = e->getStringAttribute ("name");
            auto kits = juce::StringArray::fromTokens (e->getStringAttribute ("kit"), " ", ""), fx = juce::StringArray::fromTokens (e->getStringAttribute ("fx"), " ", ""), mix = juce::StringArray::fromTokens (e->getStringAttribute ("mix"), " ", "");
            for (int d = 0; d < numDrums; ++d) p.kit[(size_t) d] = juce::jlimit (0, numKits - 1, kits[d].getIntValue());
            for (int i = 0; i < numFx; ++i) p.fx[(size_t) i] = juce::jlimit (0.f, 1.f, fx[i].getFloatValue());
            p.hasMix = mix.size() == numDrums * 10;
            if (p.hasMix) for (int i = 0; i < mix.size(); ++i) p.mix[(size_t) i / 10][(size_t) i % 10] = mix[i].getFloatValue();
            saved.push_back (p);
        }
        return;
    }
}

void Library::savePresets()
{
    juce::XmlElement x ("KITS");
    for (auto& p : saved)
    {
        auto* e = x.createNewChildElement ("KIT"); e->setAttribute ("name", p.name);
        juce::StringArray kits, fx, mix;
        for (auto k : p.kit) kits.add (juce::String (k));
        for (auto f : p.fx) fx.add (juce::String (f));
        for (auto& d : p.mix) for (auto v : d) mix.add (juce::String (v));
        e->setAttribute ("kit", kits.joinIntoString (" ")); e->setAttribute ("fx", fx.joinIntoString (" "));
        if (p.hasMix) e->setAttribute ("mix", mix.joinIntoString (" "));
    }
    presetFile().getParentDirectory().createDirectory();
    x.writeTo (presetFile());
}
