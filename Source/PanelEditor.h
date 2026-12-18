// Generic grouped-knob editor shared by Kit84 and Poly78.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <memory>
#include <vector>

namespace ui
{
struct Group
{
    juce::String title;
    std::vector<juce::String> paramIds;
    bool triggerable = false; // clicking the title calls onHeaderClick
};

class Look : public juce::LookAndFeel_V4
{
public:
    juce::Colour accent;
    explicit Look (juce::Colour a) : accent (a)
    {
        setColour (juce::ResizableWindow::backgroundColourId, juce::Colour (0xff17181c));
        setColour (juce::Label::textColourId, juce::Colour (0xffd8d8d8));
        setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff23252b));
        setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff3a3d45));
        setColour (juce::ComboBox::textColourId, juce::Colours::white);
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff23252b));
        setColour (juce::PopupMenu::highlightedBackgroundColourId, accent.darker (0.3f));
        setColour (juce::ToggleButton::tickColourId, accent);
        setColour (juce::ToggleButton::textColourId, juce::Colour (0xffd8d8d8));
        setColour (juce::TextButton::buttonColourId, juce::Colour (0xff23252b));
    }
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float a0, float a1, juce::Slider& sl) override
    {
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.0f);
        const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
        const auto c = b.getCentre();
        const float ang = a0 + pos * (a1 - a0);
        juce::Path track; track.addCentredArc (c.x, c.y, r - 2, r - 2, 0, a0, a1, true);
        g.setColour (juce::Colour (0xff33363e)); g.strokePath (track, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        const bool bipolar = sl.getMinimum() < 0.0 && sl.getMaximum() > 0.0;
        const float from = bipolar ? a0 + (float) sl.valueToProportionOfLength (0.0) * (a1 - a0) : a0;
        juce::Path val; val.addCentredArc (c.x, c.y, r - 2, r - 2, 0, juce::jmin (from, ang), juce::jmax (from, ang), true);
        g.setColour (accent); g.strokePath (val, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (juce::Colour (0xff2a2c33)); g.fillEllipse (c.x - r * 0.62f, c.y - r * 0.62f, r * 1.24f, r * 1.24f);
        juce::Path ptr; ptr.addRoundedRectangle (-1.5f, -r * 0.6f, 3.0f, r * 0.38f, 1.5f);
        g.setColour (juce::Colours::white); g.fillPath (ptr, juce::AffineTransform::rotation (ang).translated (c.x, c.y));
    }
};

class PanelEditor : public juce::AudioProcessorEditor
{
public:
    std::function<void (int)> onHeaderClick;

    PanelEditor (juce::AudioProcessor& p, juce::AudioProcessorValueTreeState& s, juce::String title,
                 juce::String subtitle, juce::Colour accent, std::vector<Group> groupsIn, int width)
        : juce::AudioProcessorEditor (p), state (s), look (accent), groups (std::move (groupsIn)),
          titleText (std::move (title)), subText (std::move (subtitle))
    {
        setLookAndFeel (&look);
        presetBox.setTextWhenNothingSelected ("Presets");
        for (int i = 0; i < p.getNumPrograms(); ++i) presetBox.addItem (p.getProgramName (i), i + 1);
        presetBox.setSelectedId (p.getCurrentProgram() + 1, juce::dontSendNotification);
        presetBox.onChange = [this, &p] { const int i = presetBox.getSelectedId() - 1; if (i >= 0) p.setCurrentProgram (i); };
        addAndMakeVisible (presetBox);

        for (size_t gi = 0; gi < groups.size(); ++gi)
        {
            auto hdr = std::make_unique<juce::TextButton> (groups[gi].title);
            hdr->setColour (juce::TextButton::buttonColourId, groups[gi].triggerable ? accent.withAlpha (0.25f) : juce::Colour (0x00000000));
            hdr->setColour (juce::TextButton::textColourOffId, juce::Colours::white);
            const int idx = (int) gi;
            if (groups[gi].triggerable) hdr->onClick = [this, idx] { if (onHeaderClick) onHeaderClick (idx); };
            else hdr->setEnabled (false);
            addAndMakeVisible (*hdr);
            headers.push_back (std::move (hdr));

            for (auto& id : groups[gi].paramIds)
            {
                auto* prm = state.getParameter (id);
                jassert (prm != nullptr);
                Ctl c; c.group = idx;
                c.label = std::make_unique<juce::Label> ("", shortName (prm->getName (32), groups[gi].title));
                c.label->setJustificationType (juce::Justification::centred);
                c.label->setFont (juce::FontOptions (11.0f));
                addAndMakeVisible (*c.label);
                if (auto* ch = dynamic_cast<juce::AudioParameterChoice*> (prm))
                {
                    auto cb = std::make_unique<juce::ComboBox>();
                    cb->addItemList (ch->choices, 1);
                    c.combo = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (state, id, *cb);
                    c.comp = std::move (cb); c.wide = true;
                }
                else if (dynamic_cast<juce::AudioParameterBool*> (prm) != nullptr)
                {
                    auto tb = std::make_unique<juce::ToggleButton>();
                    c.button = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (state, id, *tb);
                    c.comp = std::move (tb);
                }
                else
                {
                    auto sl = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
                    sl->setPopupDisplayEnabled (true, true, this);
                    sl->setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
                    c.slider = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, id, *sl);
                    c.comp = std::move (sl);
                }
                addAndMakeVisible (*c.comp);
                ctls.push_back (std::move (c));
            }
        }
        layoutWidth = width;
        setSize (width, computeLayout (false));
    }
    ~PanelEditor() override { setLookAndFeel (nullptr); }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff17181c));
        g.setColour (look.accent);
        g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
        g.drawText (titleText, 16, 8, 300, 30, juce::Justification::centredLeft);
        g.setColour (juce::Colour (0xff8a8d96));
        g.setFont (juce::FontOptions (12.0f));
        g.drawText (subText, 16, 34, getWidth() - 260, 16, juce::Justification::centredLeft);
        for (auto& r : boxes)
        {
            g.setColour (juce::Colour (0xff1f2126)); g.fillRoundedRectangle (r.toFloat(), 6.0f);
            g.setColour (juce::Colour (0xff2c2f36)); g.drawRoundedRectangle (r.toFloat(), 6.0f, 1.0f);
        }
    }
    void resized() override { computeLayout (true); presetBox.setBounds (getWidth() - 236, 14, 220, 26); }

private:
    struct Ctl
    {
        int group = 0; bool wide = false;
        std::unique_ptr<juce::Component> comp;
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> combo;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> button;
    };
    juce::AudioProcessorValueTreeState& state;
    Look look;
    std::vector<Group> groups;
    juce::String titleText, subText;
    juce::ComboBox presetBox;
    std::vector<std::unique_ptr<juce::TextButton>> headers;
    std::vector<Ctl> ctls;
    std::vector<juce::Rectangle<int>> boxes;
    int layoutWidth = 900;

    static juce::String shortName (juce::String n, const juce::String& group)
    {
        if (n.startsWithIgnoreCase (group + " ")) n = n.substring (group.length() + 1);
        return n;
    }

    static constexpr int kKnob = 62, kWide = 110, kBoxH = 112, kPad = 8, kTop = 58;

    int computeLayout (bool apply)
    {
        if (apply) boxes.clear();
        int x = kPad, y = kTop;
        for (size_t gi = 0; gi < groups.size(); ++gi)
        {
            int w = 12;
            for (auto& c : ctls) if (c.group == (int) gi) w += c.wide ? kWide : kKnob;
            w = juce::jmax (w, 130);
            if (x + w > layoutWidth - kPad && x > kPad) { x = kPad; y += kBoxH + kPad; }
            if (apply)
            {
                juce::Rectangle<int> box (x, y, w, kBoxH);
                boxes.push_back (box);
                headers[gi]->setBounds (box.getX() + 4, box.getY() + 3, box.getWidth() - 8, 20);
                int cx = box.getX() + 6;
                for (auto& c : ctls)
                {
                    if (c.group != (int) gi) continue;
                    const int cw = c.wide ? kWide : kKnob;
                    if (c.wide) c.comp->setBounds (cx + 4, box.getY() + 42, cw - 8, 24);
                    else if (dynamic_cast<juce::ToggleButton*> (c.comp.get())) c.comp->setBounds (cx + cw / 2 - 12, box.getY() + 40, 26, 26);
                    else c.comp->setBounds (cx + 4, box.getY() + 26, cw - 8, cw - 8);
                    c.label->setBounds (cx, box.getY() + kBoxH - 24, cw, 18);
                    cx += cw;
                }
            }
            x += w + kPad;
        }
        return y + kBoxH + kPad;
    }
};
} // namespace ui
