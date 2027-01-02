// Loads an installed Konfekte the way a music app does, to check what is inside it and that songs survive an update.
//   KonfekteHost names <x.vst3>             the maker in every field of the VST3 itself
//   KonfekteHost list                       the copies of the Audio Unit that the Mac knows
//   KonfekteHost save <plugin> <song>       changes settings and saves them as a song would
//   KonfekteHost load <plugin> <song>       opens that song and compares everything
// <plugin> is the path of a VST3, or "au".
#include <juce_audio_utils/juce_audio_utils.h>
#include <pluginterfaces/base/ipluginbase.h>
#include <iostream>
#if JUCE_MAC
 #include <CoreFoundation/CoreFoundation.h>
#else
 #include <dlfcn.h>
#endif
using namespace Steinberg;
static const char* maker = KONFEKTE_MAKER;

static int names (const juce::File& file)
{
    using Get = IPluginFactory* (*)();
   #if JUCE_MAC
    auto url = CFURLCreateFromFileSystemRepresentation (nullptr, (const UInt8*) file.getFullPathName().toRawUTF8(), (CFIndex) file.getFullPathName().getNumBytesAsUTF8(), true);
    auto bundle = CFBundleCreate (nullptr, url);
    if (bundle == nullptr || ! CFBundleLoadExecutable (bundle)) { std::cout << "FAIL  can't load it" << std::endl; return 1; }
    auto entry = (bool (*) (CFBundleRef)) CFBundleGetFunctionPointerForName (bundle, CFSTR ("bundleEntry")); if (entry != nullptr) entry (bundle);
    auto get = (Get) CFBundleGetFunctionPointerForName (bundle, CFSTR ("GetPluginFactory"));
   #else
    auto lib = dlopen (file.getChildFile ("Contents/x86_64-linux/" + file.getFileNameWithoutExtension() + ".so").getFullPathName().toRawUTF8(), RTLD_NOW);
    if (lib == nullptr) { std::cout << "FAIL  " << dlerror() << std::endl; return 1; }
    auto entry = (bool (*) (void*)) dlsym (lib, "ModuleEntry"); if (entry != nullptr) entry (lib);
    auto get = (Get) dlsym (lib, "GetPluginFactory");
   #endif
    int bad = 0, seen = 0;
    auto check = [&] (const juce::String& field, const juce::String& got) { const bool ok = got == (field.contains ("vendor") ? maker : "Konfekte"); ++seen; bad += ! ok; std::cout << (ok ? "ok    " : "FAIL  ") << field << ": " << got << std::endl; };
    auto* f = get(); PFactoryInfo info; f->getFactoryInfo (&info); check ("factory vendor", juce::String::fromUTF8 (info.vendor));
    const TUID id2 = INLINE_UID (0x0007B650, 0xF24B4C0B, 0xA464EDB9, 0xF00B2ABB), id3 = INLINE_UID (0x4555A2AB, 0xC1234E57, 0x9B122910, 0x36878931);
    IPluginFactory2* f2 = nullptr; IPluginFactory3* f3 = nullptr; f->queryInterface (id2, (void**) &f2); f->queryInterface (id3, (void**) &f3);
    if (f2 == nullptr || f3 == nullptr) { std::cout << "FAIL  an interface is missing" << std::endl; return 1; }
    for (int32 i = 0; i < f->countClasses(); ++i)
    {
        const auto n = "class " + juce::String (i) + " "; PClassInfo c; PClassInfo2 c2; PClassInfoW w;
        if (f->getClassInfo (i, &c) != kResultOk || f2->getClassInfo2 (i, &c2) != kResultOk || f3->getClassInfoUnicode (i, &w) != kResultOk) { std::cout << "FAIL  " << n << "can't be read" << std::endl; ++bad; continue; }
        check (n + "name", juce::String::fromUTF8 (c.name)); check (n + "name, 2", juce::String::fromUTF8 (c2.name)); check (n + "vendor, 2", juce::String::fromUTF8 (c2.vendor));
        check (n + "name, Unicode", juce::String (juce::CharPointer_UTF16 ((const juce::CharPointer_UTF16::CharType*) w.name))); check (n + "vendor, Unicode", juce::String (juce::CharPointer_UTF16 ((const juce::CharPointer_UTF16::CharType*) w.vendor)));
    }
    return bad != 0 || seen < 11;
}

// JUCE adds these to a VST3 to carry MIDI. They are not settings, and no song keeps them.
static bool isWire (const juce::AudioProcessorParameter& q) { return q.getName (100).startsWith ("MIDI CC"); }
static juce::String values (juce::AudioPluginInstance& p)
{
    juce::String s; for (auto* q : p.getParameters()) if (! isWire (*q)) s << q->getName (100) << " = " << juce::String (q->getValue(), 4) << "\n"; return s;
}

// the song's own XML, out of whatever the format wraps around it
static juce::String inside (const juce::MemoryBlock& m)
{
    juce::MemoryBlock b (m);
    if (auto x = juce::AudioProcessor::getXmlFromBinary (m.getData(), (int) m.getSize())) if (auto* c = x->getChildByName ("IComponent")) { b.reset(); b.fromBase64Encoding (c->getAllSubText()); }
    const std::string all ((const char*) b.getData(), b.getSize()); const auto a = all.find ("<KONFEKTE"), z = all.find ("</KONFEKTE>");
    return a == std::string::npos || z == std::string::npos ? juce::String() : juce::String::fromUTF8 (all.data() + a, (int) (z - a));
}

// makes the song use the person's first saved kit. If that kit goes missing, Konfekte opens the song with "mix" instead.
static void useSavedKit (juce::MemoryBlock& m)
{
    auto swap = [] (juce::MemoryBlock& b) { std::string s ((const char*) b.getData(), b.getSize()); const auto at = s.find ("current=\"k0\""); if (at != std::string::npos) { s[at + 9] = 'm'; b.replaceAll (s.data(), s.size()); } };
    auto x = juce::AudioProcessor::getXmlFromBinary (m.getData(), (int) m.getSize()); auto* c = x != nullptr ? x->getChildByName ("IComponent") : nullptr;
    if (c == nullptr) { swap (m); return; }
    juce::MemoryBlock b; b.fromBase64Encoding (c->getAllSubText()); swap (b); c->deleteAllTextElements(); c->addTextElement (b.toBase64Encoding()); juce::AudioProcessor::copyXmlToBinary (*x, m);
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const juce::String what (argc > 1 ? argv[1] : "");
    if (what == "names" && argc > 2) return names (juce::File (juce::String::fromUTF8 (argv[2])));
    juce::AudioPluginFormatManager formats; juce::addDefaultFormatsToManager (formats);
    auto find = [&] (const juce::String& plugin)
    {
        juce::OwnedArray<juce::PluginDescription> found;
        for (auto* f : formats.getFormats())
        {
            if (plugin != "au" && f->getName() == "VST3") f->findAllTypesForFile (found, plugin);
            if (plugin == "au" && f->getName() == "AudioUnit") for (auto& id : f->searchPathsForPlugins ({}, true, false)) if (id.contains ("Kon1,Knfk")) { std::cout << id << std::endl; f->findAllTypesForFile (found, id); }
        }
        return found;
    };
    if (what == "list") { const auto n = find ("au").size(); std::cout << n << " in the list" << std::endl; if (n != 1) return 1; const auto by = find ("au")[0]->manufacturerName; std::cout << "by " << by << std::endl; return by != maker; }
    if (argc < 4) return 2;
    auto found = find (juce::String::fromUTF8 (argv[2])); if (found.isEmpty()) { std::cout << "FAIL  no plugin there" << std::endl; return 1; }
    juce::String error; auto p = formats.createPluginInstance (*found[0], 44100, 512, error); if (p == nullptr) { std::cout << "FAIL  " << error << std::endl; return 1; }
    std::cout << p->getName() << " " << found[0]->version << " by " << found[0]->manufacturerName << ", " << found[0]->pluginFormatName << std::endl;
    p->prepareToPlay (44100, 512); const juce::File song (juce::String::fromUTF8 (argv[3])), list (song.getFullPathName() + ".txt"), xml (song.getFullPathName() + ".xml");
    auto run = [&] { juce::AudioBuffer<float> b (juce::jmax (p->getTotalNumInputChannels(), p->getTotalNumOutputChannels()), 512); juce::MidiBuffer m; for (int i = 0; i < 20; ++i) { b.clear(); p->processBlock (b, m); juce::MessageManager::getInstance()->runDispatchLoopUntil (10); } };
    run(); juce::MemoryBlock m;
    if (what == "save")
    {
        int i = 0; for (auto* q : p->getParameters()) if (! isWire (*q) && ++i % 3 == 0) q->setValueNotifyingHost (q->getValue() > .5f ? .25f : .75f);
        run(); p->getStateInformation (m);
        useSavedKit (m); p->setStateInformation (m.getData(), (int) m.getSize()); run(); m.reset(); p->getStateInformation (m);
        song.replaceWithData (m.getData(), m.getSize()); list.replaceWithText (values (*p), false, false, "\n"); xml.replaceWithText (inside (m), false, false, "\n");
        std::cout << i << " parameters, " << m.getSize() << " bytes" << std::endl; const bool kit = inside (m).contains ("current=\"m0\""); std::cout << (kit ? "ok    " : "FAIL  ") << "the song uses a saved kit" << std::endl; return ! kit;
    }
    const auto before = values (*p); song.loadFileAsData (m); p->setStateInformation (m.getData(), (int) m.getSize()); run();
    const bool fresh = before != list.loadFileAsString(), same = values (*p) == list.loadFileAsString(); m.reset(); p->getStateInformation (m); const bool state = inside (m) == xml.loadFileAsString() && inside (m).isNotEmpty();
    std::cout << (fresh ? "ok    " : "FAIL  ") << "a new one starts out different" << std::endl << (same ? "ok    " : "FAIL  ") << "every parameter is as it was saved" << std::endl << (state ? "ok    " : "FAIL  ") << "so is everything else in the song" << std::endl;
    if (! same) std::cout << values (*p) << "--- saved\n" << list.loadFileAsString(); if (! state) std::cout << inside (m) << "\n--- saved\n" << xml.loadFileAsString() << std::endl;
    return ! (fresh && same && state);
}
