#pragma once
#include "Processor.h"
#include "Updates.h"

// Text the way the design was drawn: Fredoka, sizes in pixels, centred on its line.
enum Weight { medium, semi, bold };
juce::Font font (float px, Weight);
juce::String dragName (const juce::File&);                              // how a dragged file is named to the DAW
void txt (juce::Graphics&, const juce::String&, float x, float y, float w, float lineHeight, float px, Weight, juce::uint32 colour, juce::Justification = juce::Justification::left);

struct Btn : juce::Button
{
    Btn (const juce::String& label, std::function<void()> click) : Button (label) { setTitle (label); onClick = std::move (click); setMouseCursor (juce::MouseCursor::PointingHandCursor); setWantsKeyboardFocus (false); setMouseClickGrabsKeyboardFocus (false); }
    std::function<void (juce::Graphics&, Btn&)> draw;
    void paintButton (juce::Graphics& g, bool, bool) override { if (draw) draw (g, *this); }
};

struct Slide : juce::Slider                                      // a drag anywhere moves it, a double-click resets it
{
    Slide (juce::RangedAudioParameter& p, const juce::String& label);
    std::function<void (juce::Graphics&, Slide&)> draw;
    std::function<void()> released, moved;
    void paint (juce::Graphics& g) override { if (draw) draw (g, *this); }
    void valueChanged() override { repaint(); if (moved && isMouseButtonDown()) moved(); }
    void stoppedDragging() override { if (released) released(); }
    float part() { return (float) valueToProportionOfLength (getValue()); }
    juce::RangedAudioParameter& param;
private:
    juce::SliderParameterAttachment link;
};

struct Look : juce::LookAndFeel_V4
{
    Look();
    juce::Slider::SliderLayout getSliderLayout (juce::Slider& s) override { return { s.getLocalBounds(), {} }; }
    int getSliderThumbRadius (juce::Slider&) override { return 0; }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return font (12, medium); }
    juce::Font getPopupMenuFont() override { return font (13, medium); }
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    void drawTextEditorOutline (juce::Graphics&, int, int, juce::TextEditor&) override {}
    void fillTextEditorBackground (juce::Graphics&, int, int, juce::TextEditor&) override;
    void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int, int, int, int, bool, int, int, bool, bool) override;
};

class MainView;
class Window;
enum class Panel { none, drum, kits, grooves, settings, help };

class KonfekteEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::Timer
{
public:
    explicit KonfekteEditor (KonfekteProcessor&);
    ~KonfekteEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff0d0a14)); }
    void open (Panel, int drum = -1);
    void close() { open (Panel::none); }
    void setZoom (int percent);
    MainView& view() { return *main; }
    KonfekteProcessor& p;
    // where the grooves window was left
    juce::String query; int style = -1, tempo = 0;
    std::vector<int> found() const;
    void frame();                                                       // one step of everything that moves
    static inline double pretendTime = -1;                              // for making videos: seconds, instead of the computer's clock
    void stepGroove (int);
    void pickFamily (int, bool play);
    updates::Checker updates;                                           // asks GitHub for a newer Konfekte, once a day
private:
    void timerCallback() override { if (pretendTime < 0) frame(); }
    Look look;
    std::unique_ptr<MainView> main; std::unique_ptr<Window> window;
    int seen = -1, seenNews = -1; Panel panel = Panel::none; int drum = 1;
};
