// Checks the plugin without a DAW: sounds, outputs, grooves, MIDI files, saving, and pictures of the window.
#include "../Source/Editor.h"
#include <iostream>
static int failed = 0;
#define CHECK(x) do { const bool ok = (x); if (! ok) ++failed; std::cout << (ok ? "ok    " : "FAIL  ") << #x << std::endl; } while (0)
static float db (float x) { return juce::Decibels::gainToDecibels (x, -120.f); }
struct Head : juce::AudioPlayHead { double bpm = 100, ppq = 0; bool roll = false; juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (bpm); i.setPpqPosition (ppq); i.setPpqPositionOfLastBarStart (std::floor (ppq / 4) * 4); i.setIsPlaying (roll); return i; } };
static juce::AudioBuffer<float> run (KonfekteProcessor& p, std::vector<std::pair<int, int>> notes, double secs, int vel = 120, int block = 512)
{
    const double sr = p.getSampleRate(); juce::AudioBuffer<float> all (p.getTotalNumOutputChannels(), (int) (secs * sr)); all.clear();
    for (int at = 0; at < all.getNumSamples(); at += block)
    {
        const int n = juce::jmin (block, all.getNumSamples() - at); juce::AudioBuffer<float> b (all.getNumChannels(), n); juce::MidiBuffer m;
        for (auto& e : notes) if (e.first >= at && e.first < at + n) m.addEvent (juce::MidiMessage::noteOn (10, e.second, (juce::uint8) vel), e.first - at);
        b.clear(); p.processBlock (b, m); for (int c = 0; c < b.getNumChannels(); ++c) all.copyFrom (c, at, b, c, 0, n);
    }
    return all;
}
static float peak (const juce::AudioBuffer<float>& b, int ch, int from = 0, int n = -1) { return b.getMagnitude (ch, from, n < 0 ? b.getNumSamples() - from : n); }
static void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    setenv ("KONFEKTE_FAKE_UPDATE", "0.0.1", 0);                          // an old version: no notice, and nothing asks GitHub
    if (argc > 5 && juce::String (argv[1]) == "--render")                 // family, block, kit, file: one block as audio, to compare with the listening page
    {
        KonfekteProcessor p; p.setRateAndBufferSizeDetails (44100, 512); p.prepareToPlay (44100, 512); p.load ("k" + juce::String (argv[4]), false); if (argc > 6) p.set (p.chaos, (float) std::atof (argv[6])); p.family = std::atoi (argv[2]); int s = 0, v = std::atoi (argv[3]);
        while (v >= (int) p.library->families[(size_t) p.family].parts[(size_t) s].size()) v -= (int) p.library->families[(size_t) p.family].parts[(size_t) s++].size();
        p.library->settings.setValue ("drag", "audio"); const auto f = p.writeBlock (s, v); p.library->settings.setValue ("drag", "midi"); return f.copyFileTo (juce::File (argv[5])) ? 0 : 1;
    }
    if (argc > 2 && juce::String (argv[1]) == "--film")                   // pictures at 30 a second and the sound that goes with them
    {
        const juce::File dir (argv[2]); dir.deleteRecursively(); dir.createDirectory(); KonfekteProcessor p; Head h; h.bpm = 170; p.setPlayHead (&h); p.setRateAndBufferSizeDetails (44100, 490); p.prepareToPlay (44100, 490); p.library->settings.setValue ("seenHelp", true);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); auto& e = *dynamic_cast<KonfekteEditor*> (ed.get()); KonfekteEditor::pretendTime = 0; pump (50);
        juce::AudioBuffer<float> all (2, 44100 * 60), b (p.getTotalNumOutputChannels(), 490); all.clear(); juce::MidiBuffer m; int at = 0, f = 0; double paint = 0;
        auto go = [&] (double secs) { for (int n = juce::roundToInt (secs * 30); --n >= 0; ++f) { for (int i = 0; i < 3; ++i) { b.clear(); p.processBlock (b, m); for (int c = 0; c < 2; ++c) all.copyFrom (c, at, b, c, 0, 490); at += 490; } KonfekteEditor::pretendTime += 1 / 30.; pump (2); e.frame(); const auto t = juce::Time::getMillisecondCounterHiRes(); auto im = e.createComponentSnapshot (e.getLocalBounds(), true, 1.f); paint += juce::Time::getMillisecondCounterHiRes() - t; juce::FileOutputStream o (dir.getChildFile (juce::String (f).paddedLeft ('0', 5) + ".jpg")); juce::JPEGImageFormat j; j.setQuality (.93f); j.writeImageToStream (im, o); } };
        const double bar = 4 * 60 / 170.; go (.7); p.section = 1; p.variation = 0; p.startGroove(); go (4 * bar); p.section = 2; p.variation = 0; p.startGroove(); go (2 * bar);
        for (int i = 1; i <= 20; ++i) { p.set (p.chaos, .035f * (float) i); go (bar / 10); } go (2 * bar); p.newChaos(); go (2 * bar); p.dice(); go (2 * bar); p.dice(); go (2 * bar); p.section = 3; p.variation = 1; p.startGroove(); go (bar); p.section = 2; p.variation = 3; p.startGroove(); go (4 * bar); p.stopGroove(); go (1);
        auto w = juce::WavAudioFormat().createWriterFor (*new std::unique_ptr<juce::OutputStream> (dir.getChildFile ("sound.wav").createOutputStream()), juce::AudioFormatWriterOptions{}.withSampleRate (44100).withNumChannels (2).withBitsPerSample (16)); w->writeFromAudioSampleBuffer (all, 0, at); std::cout << f << " frames, ms a frame for the whole window " << paint / f << std::endl; return 0;
    }
    const juce::File shots (argc > 1 ? argv[1] : "/tmp/shots"); shots.createDirectory();
    auto t0 = juce::Time::getMillisecondCounterHiRes(); KonfekteProcessor p; std::cout << "start-up ms " << juce::Time::getMillisecondCounterHiRes() - t0 << std::endl;
    CHECK (p.library->families.size() == 40);
    for (int k = 0; k < numKits; ++k) for (int s = 0; s < numSlots; ++s) if (p.library->bank()->kits[k][s].empty()) { ++failed; std::cout << "FAIL no sound " << k << " " << s << std::endl; }
    p.setRateAndBufferSizeDetails (44100, 512); p.prepareToPlay (44100, 512);
    CHECK (p.getTotalNumOutputChannels() == 24);

    const int notes[] = { 36, 38, 40, 39, 42, 46, 43, 47, 50, 49, 51, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71 };
    for (int k = 0; k < numKits; ++k) { p.load ("k" + juce::String (k), false); std::cout << kitName (k).paddedRight (' ', 13); for (int n : notes) { auto b = run (p, { { 100, n } }, .8); const float x = db (peak (b, 0)); std::cout << juce::String (x, 0).paddedLeft (' ', 4); if (x < -40 || x > 0) { ++failed; std::cout << " FAIL"; } } std::cout << std::endl; }
    p.load ("k0", false);
    { auto b = run (p, { { 1000, 36 } }, .5); int on = 0; while (std::abs (b.getSample (0, on)) < .02f) ++on; std::cout << "onset " << on << std::endl; CHECK (on >= 1000 && on < 1900); }
    { auto a = db (peak (run (p, { { 0, 36 } }, .5, 127), 0)), c = db (peak (run (p, { { 0, 36 } }, .5, 40), 0)); std::cout << "loud " << a << " soft " << c << std::endl; CHECK (a - c > 4); }
    // closed hat cuts open hat
    { auto a = run (p, { { 0, 46 } }, .6), b = run (p, { { 0, 46 }, { 1500, 42 } }, .6); CHECK (db (peak (b, 0, 4300, 1500)) < db (peak (a, 0, 4300, 1500)) - 10); }
    // the outputs
    { p.set (p.multi, 1); auto b = run (p, { { 0, 36 }, { 0, 38 }, { 0, 39 }, { 0, 42 }, { 300, 46 }, { 0, 48 }, { 0, 49 }, { 0, 60 }, { 0, 64 }, { 0, 69 } }, .5); bool all = true; for (int i = 1; i <= numDrums; ++i) all = all && peak (b, i * 2) > .005f; CHECK (all); CHECK (peak (b, 0) == 0); CHECK (peak (b, 22) == 0);
      auto k = run (p, { { 0, 36 } }, .5); CHECK (peak (k, 2) > .1f && peak (k, 4) == 0); p.set (p.fx[fxSpace], .6f); k = run (p, { { 20000, 38 } }, 2); std::cout << "reverb out " << db (peak (k, 22)) << std::endl; CHECK (peak (k, 22) > .005f); p.set (p.multi, 0); p.set (p.fx[fxSpace], 0); run (p, {}, 3); }
    // every setting at its extremes stays finite and changes the sound
    p.set (p.fx[fxAlive], 0); auto base = run (p, { { 0, 38 } }, .6);
    auto differs = [&] (juce::RangedAudioParameter* q, float v, const char* n) { const float old = p.get (q); run (p, {}, .5); p.set (q, v); pump (5); auto b = run (p, { { 0, 38 } }, .6); float d = 0, m = 0; for (int i = 0; i < b.getNumSamples(); ++i) { d = juce::jmax (d, std::abs (b.getSample (0, i) - base.getSample (0, i)) + std::abs (b.getSample (1, i) - base.getSample (1, i))); m = juce::jmax (m, std::abs (b.getSample (0, i))); } const bool ok = std::isfinite (m) && m < 3 && d > .004f; if (! ok) ++failed; std::cout << (ok ? "ok    " : "FAIL  ") << n << " " << v << " peak " << juce::String (db (m), 1) << " change " << juce::String (d, 3) << std::endl; p.set (q, old); pump (5); };
    for (int i = 0; i < numFx - 1; ++i) if (i != fxPump) differs (p.fx[i], 1, fxParams[i].name);
    { p.set (p.multi, 1); auto with = [&] (float v) { p.set (p.fx[fxPump], v); run (p, {}, .5); return run (p, { { 0, 49 }, { 11025, 36 } }, 1); }; auto a = with (0), b = with (1); const int ch = (cym + 1) * 2; CHECK (db (peak (b, ch, 12500, 1500)) < db (peak (a, ch, 12500, 1500)) - 3); p.set (p.multi, 0); p.set (p.fx[fxPump], 0); run (p, {}, 1); }
    for (int i = 0; i < numDrumParams; ++i) { const auto& q = drumParams[i]; if (i != dDyn) { if (q.min < 0 && i != dTime) differs (p.dp[snare][i], q.min, q.name); if (q.def != q.max) differs (p.dp[snare][i], q.max, q.name); else differs (p.dp[snare][i], .2f, q.name); } }
    { p.set (p.dp[snare][dTime], -30); pump (30); CHECK (p.getLatencySamples() == 1323); p.set (p.dp[snare][dTime], 0); pump (30); CHECK (p.getLatencySamples() == 0); }
    // each kit's drum keeps its own tuning
    { p.set (p.dp[snare][dPitch], 5); p.setKit (snare, 4); CHECK (p.get (p.dp[snare][dPitch]) == 0); p.setKit (snare, 0); CHECK (p.get (p.dp[snare][dPitch]) == 5); CHECK (p.current == "mix" && p.mixFrom() == "Sparkle"); }
    p.locked[kick] = true; p.load ("k6", false); CHECK (p.kit[kick]->getIndex() == 0 && p.kit[snare]->getIndex() == 6 && p.kept() == 1); p.locked[kick] = false; p.load ("mix", false); CHECK (p.kit[snare]->getIndex() == 0);
    // the song remembers it all
    { p.family = 30; p.variation = 1; p.chaosSeed = 5; p.set (p.chaos, .4f); p.set (p.loop, 3); juce::MemoryBlock m; p.getStateInformation (m); KonfekteProcessor q; q.setStateInformation (m.getData(), (int) m.getSize()); CHECK (q.get (q.dp[snare][dPitch]) == 5 && q.current == "mix" && q.family == 30 && q.variation == 1 && q.kit[snare]->getIndex() == 0 && q.chaosSeed == 5 && std::abs (q.get (q.chaos) - .4f) < .01f && q.loop->getIndex() == 3); pump (20); CHECK (q.get (q.dp[snare][dPitch]) == 5); }
    p.set (p.chaos, 0); p.set (p.loop, 0); p.set (p.dp[snare][dPitch], 0); p.set (p.fx[fxAlive], 0);
    // grooves
    { Head h; p.setPlayHead (&h); int bad = 0, count = 0; for (size_t f = 0; f < p.library->families.size(); ++f) { p.family = (int) f; for (int s = 0; s < 6; ++s) for (int v = 0; p.block (s, v); ++v) { ++count; const auto m = p.midi (s, v); juce::MemoryInputStream in (m, false); juce::MidiFile file; const auto* b = p.block (s, v); int ons = 0; juce::String sig; if (! file.readFrom (in) || file.getNumTracks() != 1) { ++bad; continue; } for (auto* e : *file.getTrack (0)) { ons += e->message.isNoteOn(); if (e->message.isTimeSignatureMetaEvent()) { int n = 0, d = 0; e->message.getTimeSignatureInfo (n, d); sig = juce::String (n) + "/" + juce::String (d); } } if (ons != (int) b->notes.size() || file.getLastTimestamp() != b->length || sig != p.library->families[f].signature() || b->length != b->bars * (sig == "4/4" ? 384 : 288)) ++bad; } }
      std::cout << count << " blocks, bad " << bad << std::endl; CHECK (count == 720 && bad == 0);
      { p.library->settings.setValue ("tempo", "host"); int noTempo = 0; for (size_t f = 0; f < p.library->families.size(); ++f) { p.family = (int) f; const auto m = p.midi (1, 0); juce::MemoryInputStream in (m, false); juce::MidiFile file; file.readFrom (in); double bpm = 0; for (auto* e : *file.getTrack (0)) if (e->message.isTempoMetaEvent()) bpm = 60 / e->message.getTempoSecondsPerQuarterNote(); noTempo += std::abs (bpm - p.library->families[f].bpm) > .01; } CHECK (noTempo == 0); }      // the DAW can take over the tempo
      p.family = 0; p.section = 1; p.variation = 0; p.startGroove(); auto b = run (p, {}, 6); CHECK (p.isPlaying() && peak (b, 0) > .1f); std::cout << "groove peak " << db (peak (b, 0)) << std::endl; p.stopGroove(); run (p, {}, .1); CHECK (! p.isPlaying());
      auto f = p.writeBlock (1, 0); CHECK (f.hasFileExtension ("mid") && f.getSize() > 50); std::cout << f.getFullPathName() << std::endl;
      p.library->settings.setValue ("drag", "audio"); t0 = juce::Time::getMillisecondCounterHiRes(); f = p.writeBlock (1, 0); std::cout << f.getFileName() << " " << f.getSize() << " bytes, ms " << juce::Time::getMillisecondCounterHiRes() - t0 << std::endl; CHECK (f.getSize() > 1000000); p.library->settings.setValue ("drag", "midi"); p.setPlayHead (nullptr); }
    // Chaos and the break loops
    { const auto& fams = p.library->families; int wrongKick = 0, late = 0, same = 0; double n0 = 0, n1 = 0, n2 = 0; const auto t = juce::Time::getMillisecondCounterHiRes();
      for (auto& f : fams) for (auto& part : f.parts) for (auto& b : part)
      {
          const auto half = remix (b, 0, .5f, 3), full = remix (b, 0, 1, 3), again = remix (b, 0, 1, 3), other = remix (b, 4, 0, 3);
          auto has = [] (const Block& x, const Note& n) { for (auto& m : x.notes) if (m.tick == n.tick && m.note == n.note) return true; return false; };
          for (auto& x : b.notes) if (x.note == nKick && ! has (full, x)) ++wrongKick;
          for (auto* r : { &half, &full, &other }) for (auto& x : r->notes) if (x.tick < 0 || x.tick >= b.length || slotForNote (x.note) < 0) ++late;
          same += full.notes.size() == again.notes.size() && std::equal (full.notes.begin(), full.notes.end(), again.notes.begin(), [] (auto& x, auto& y) { return x.tick == y.tick && x.note == y.note && x.vel == y.vel; });
          n0 += (double) b.notes.size() / b.bars; n1 += (double) half.notes.size() / b.bars; n2 += (double) full.notes.size() / b.bars;
      }
      std::cout << "hits a bar: " << n0 / 720 << ", chaos 50: " << n1 / 720 << ", chaos 100: " << n2 / 720 << ", ms for all " << juce::Time::getMillisecondCounterHiRes() - t << std::endl; CHECK (wrongKick == 0 && late == 0 && same == 720 && n1 > n0 * 1.1 && n2 > n1 * 1.1);
      p.family = 0; p.section = 2; p.variation = 0; p.startGroove(); run (p, {}, 1); p.set (p.chaos, 1); pump (30); run (p, {}, 1); p.newChaos(); auto b = run (p, {}, 6); CHECK (p.isPlaying() && peak (b, 0) > .3f && peak (b, 0) < 1); p.stopGroove(); run (p, {}, .1); p.set (p.chaos, 0); pump (30); }
   #if JUCE_LINUX
    CHECK (dragName (juce::File (juce::String::fromUTF8 ("/tmp/Konfekte/Konfekte Guļa+1.mid"))) == "file:///tmp/Konfekte/Konfekte%20Gu%C4%BCa%2B1.mid");
   #endif
    // your own sounds
    { auto dir = Library::soundsFolder().getChildFile (kitName (0)).getChildFile ("Snare"); if (! dir.getChildFile ("x.wav").exists()) { dir.createDirectory(); auto w = dir.getChildFile ("x.wav"); { juce::AudioBuffer<float> b (1, 4410); for (int i = 0; i < 4410; ++i) b.setSample (0, i, .5f * std::sin (i * .1f)); std::unique_ptr<juce::OutputStream> os = w.createOutputStream(); auto wr = juce::WavAudioFormat().createWriterFor (os, juce::AudioFormatWriterOptions{}.withSampleRate (44100).withNumChannels (1).withBitsPerSample (16)); wr->writeFromAudioSampleBuffer (b, 0, 4410); }
      p.reloadSounds(); pump (50); CHECK (p.library->replaced == 1 && p.library->bank()->kits[0][sSnare].size() == 1); w.deleteFile(); p.reloadSounds(); pump (50); CHECK (p.library->replaced == 0 && p.library->bank()->kits[0][sSnare].size() == 1); } }
    // speed
    { p.set (p.fx[fxSpace], .4f); p.set (p.fx[fxLoud], .4f); p.startGroove(); t0 = juce::Time::getMillisecondCounterHiRes(); run (p, {}, 20, 100, 128); std::cout << "cpu % of one core " << (juce::Time::getMillisecondCounterHiRes() - t0) / 200 << std::endl; p.stopGroove(); run (p, {}, .1); p.set (p.fx[fxSpace], 0); p.set (p.fx[fxLoud], 0); }
    // pictures
    p.load ("k0", false); for (size_t i = 0; i < p.library->families.size(); ++i) if (p.library->families[i].name == "Idol Sprint") p.family = (int) i; p.section = 2; p.variation = 0; p.set (p.chaos, .6f);
    { std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); auto& e = *dynamic_cast<KonfekteEditor*> (ed.get()); auto shot = [&] (const char* n) { pump (120); auto f = shots.getChildFile (n); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (e.createComponentSnapshot (e.getLocalBounds(), true, 1.5f), o); };
      e.close(); shot ("main.png"); e.open (Panel::help); shot ("help.png"); e.open (Panel::drum, snare); shot ("drum.png"); e.open (Panel::kits); shot ("kits.png"); e.open (Panel::grooves); shot ("grooves.png"); e.open (Panel::settings); shot ("settings.png"); p.set (p.multi, 1); e.open (Panel::settings); shot ("settings2.png"); p.set (p.multi, 0); e.close(); pump (50); p.dice(); shot ("mix.png"); e.open (Panel::kits); shot ("kits2.png"); e.close(); pump (50);
    }
    { setenv ("KONFEKTE_FAKE_UPDATE", "9.9.9", 1); std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); auto& e = *dynamic_cast<KonfekteEditor*> (ed.get()); pump (120); CHECK (e.updates.notice() == "9.9.9"); auto f = shots.getChildFile ("update.png"); f.deleteFile(); { juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (e.createComponentSnapshot (e.getLocalBounds(), true, 1.5f), o); } e.updates.dismiss(); CHECK (e.updates.notice().isEmpty()); }
    std::cout << (failed ? "FAILED " : "ALL OK ") << failed << std::endl; return failed != 0;
}
