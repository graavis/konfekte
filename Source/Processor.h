#pragma once
#include "Engine.h"

// Settings of one drum. The first five belong to the sound (remembered for each kit's drum), the rest to the drum in any kit.
struct DrumParam { const char* id; const char* name; const char* hint; float def, min, max; int group; };   // group 0 Sound, 1 Mix, 2 Goofy
constexpr int numDrumParams = 15, numSoundParams = 5;
enum DrumParamId { dLen, dPitch, dAttack, dTone, dBody, dVol, dPan, dRev, dDyn, dTime, dDrunk, dStutter, dDive, dCrunch, dBack };
extern const DrumParam drumParams[numDrumParams];
struct FxParam { const char* id; const char* name; const char* what; float def; };
extern const FxParam fxParams[numFx];

class KonfekteProcessor : public juce::AudioProcessor, private juce::AudioProcessorParameter::Listener, private juce::AsyncUpdater, private juce::ChangeListener
{
public:
    KonfekteProcessor();
    ~KonfekteProcessor() override;

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Konfekte"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- for the window; message thread only ----
    juce::SharedResourcePointer<Library> library;
    std::array<juce::RangedAudioParameter*, numFx> fx {};
    std::array<std::array<juce::RangedAudioParameter*, numDrumParams>, numDrums> dp {};
    std::array<juce::AudioParameterChoice*, numDrums> kit {};
    std::array<juce::AudioParameterChoice*, numDrums + 1> out {};       // the last one is the reverb
    juce::RangedAudioParameter *chaos = nullptr; juce::AudioParameterChoice* loop = nullptr;
    juce::AudioParameterBool *multi = nullptr, *clean = nullptr, *choke = nullptr;
    juce::AudioParameterChoice* feel = nullptr;

    void set (juce::RangedAudioParameter*, float plainValue);
    float get (const juce::RangedAudioParameter* p) const { return p->convertFrom0to1 (p->getValue()); }

    juce::String current = "k0";                                        // "k" and a kit, "m" and a saved one, or "mix"
    std::array<bool, numDrums> locked {};
    juce::String title() const { return title (current); }
    juce::String title (const juce::String& id) const;
    juce::String mixFrom() const { return mix.name; }
    juce::StringArray presets() const;
    void load (const juce::String& id, bool taste);
    void step (int by);
    void setKit (int drum, int kit);                                    // one drum, which makes the kit "Your mix"
    void dice();
    void touched();                                                     // call after changing a master effect by hand
    void resetFx();
    void resetDrum (int drum);
    void saveMix (juce::String name);
    int kept() const;                                                   // drums that a padlock kept out of the current kit

    int family = 0, section = 1, variation = 0;
    const Block* block (int s, int v) const;                            // as the library has it
    int chaosSeed = 1;
    Block made (int s, int v) const;                                    // with the break loop and Chaos: what plays, shows and gets dragged
    void newChaos();
    void startGroove();
    void stopGroove();
    bool isPlaying() const { return engine.isRunning.load(); }
    float progress() const { return engine.progress.load(); }
    double grooveBpm() const;                                           // what the groove plays at, and what audio is written at
    double hostBpm() const { return lastHostBpm.load(); }

    void tap (int drum);                     // plays every sound the drum has
    void taste();                                                       // kick, hat, snare
    int hitCount (int drum) const { return engine.core.hits[(size_t) drum].load(); }

    juce::File writeBlock (int s, int v);                               // a .mid or .wav to drag into the DAW
    juce::MemoryBlock midi (int s, int v) const;
    EngineSettings settings() const;
    void reloadSounds() { library->reloadSounds(); }
    std::atomic<int> version { 0 };                                     // goes up when the window needs a fresh look

private:
    void parameterValueChanged (int, float) override;
    void parameterGestureChanged (int, bool) override {}
    void handleAsyncUpdate() override;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void syncSounds();
    Preset snapshot() const;
    void applyPreset (const Preset&, bool respectLocks);
    void updateLatency();

    static BusesProperties buses();
    using juce::AudioProcessor::processBlock;
    struct { Engine core; std::atomic<bool> isRunning { false }; std::atomic<float> progress { 0 }; } engine;
    juce::SpinLock engineLock;
    struct Tap { int slot; float vel, delay; };
    juce::AbstractFifo tapFifo { 128 }; std::array<Tap, 128> taps;
    void push (int slot, float vel, float seconds);
    std::shared_ptr<const Block> playingBlock;                              // the block being played; swapped under the lock, let go on the message thread
    void refreshBlock();
    struct Made { int family = -1, section = 0, variation = 0, loop = 0, seed = 0; float chaos = 0; bool operator== (const Made&) const = default; } playingAs;
    std::atomic<bool> isWanted { false }; std::atomic<int> command { 0 }; int seen = 0;
    std::atomic<double> lastHostBpm { 0 }, playBpm { 120 }; std::atomic<bool> followHost { true };
    std::atomic<int> latency { 0 };
    Preset mix;                                                         // "Your mix", named after the kit it came from
    std::array<std::array<std::array<float, numSoundParams>, numKits>, numDrums> sounds {};
    std::array<int, numDrums> soundKit {};
    bool restoring = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KonfekteProcessor)
};
