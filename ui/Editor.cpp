#include "Editor.h"
#include "Scope.h"
#include "BinaryData.h"
#include <array>
#include <memory>

namespace condense {
namespace {
using namespace juce;

const Colour graphite{0xff282b2c}, strip{0xff212526}, border{0xff50585b};
const Colour ink{0xffeef0ef}, muted{0xffb5bec2}, blue{0xff93cde8}, orange{0xffffa45f};

Font plex(float height, bool bold = false) {
    static const auto regular = Typeface::createSystemTypefaceFor(
        BinaryData::IBMPlexSansRegular_ttf, BinaryData::IBMPlexSansRegular_ttfSize);
    static const auto semibold = Typeface::createSystemTypefaceFor(
        BinaryData::IBMPlexSansSemiBold_ttf, BinaryData::IBMPlexSansSemiBold_ttfSize);
    return FontOptions(bold ? semibold : regular).withHeight(height * 1.18f);
}

class PanelLook final : public LookAndFeel_V4 {
public:
    PanelLook() {
        setColour(TextButton::textColourOffId, ink);
        setColour(TextButton::textColourOnId, strip);
        setColour(ComboBox::backgroundColourId, strip);
        setColour(ComboBox::outlineColourId, border);
        setColour(ComboBox::textColourId, ink);
        setColour(ComboBox::arrowColourId, ink);
        setColour(PopupMenu::backgroundColourId, strip);
        setColour(PopupMenu::textColourId, ink);
        setColour(PopupMenu::highlightedBackgroundColourId, blue);
        setColour(PopupMenu::highlightedTextColourId, strip);
        setColour(ToggleButton::textColourId, ink);
        setColour(ToggleButton::tickColourId, blue);
        setColour(Slider::trackColourId, blue);
        setColour(Slider::thumbColourId, blue);
        setColour(Slider::backgroundColourId, border);
    }

    Font getTextButtonFont(TextButton& button, int) override {
        return plex(14, button.getName() == "Bypass");
    }
    Font getComboBoxFont(ComboBox&) override { return plex(14); }
    Font getPopupMenuFont() override { return plex(14); }
    void positionComboBoxText(ComboBox& box, Label& label) override {
        label.setBounds(12, 0, box.getWidth() - 24, box.getHeight());
        label.setFont(getComboBoxFont(box));
        label.setJustificationType(Justification::centred);
    }

    void drawButtonBackground(Graphics& g, Button& button, const Colour&, bool over, bool down) override {
        if (button.getName() == "Preset arrow")
            return;
        auto fill = (button.getToggleState() || (down && button.getName() == "Listen")) ? (button.getName()=="Bypass" ? orange : blue) : strip;
        if (over) fill = fill.brighter(0.08f);
        if (!button.isEnabled()) fill = strip;
        const auto bounds = button.getLocalBounds().toFloat();
        Path shape;
        const bool left = button.isConnectedOnLeft(), right = button.isConnectedOnRight();
        const auto frame = bounds.reduced(0.5f);
        shape.addRoundedRectangle(frame.getX(), frame.getY(), frame.getWidth(), frame.getHeight(),
                                  3, 3, !left, !right, !left, !right);
        g.setColour(fill);
        g.fillPath(shape);
        g.setColour(button.hasKeyboardFocus(false) ? ink : (button.getToggleState() ? blue : border));
        g.strokePath(shape, PathStrokeType(1));
    }

    void drawToggleButton(Graphics& g, ToggleButton& button, bool, bool) override {
        const Rectangle<float> box(1.0f, button.getHeight() * 0.5f - 6, 12, 12);
        g.setColour(button.getToggleState() ? blue : ink);
        g.fillRoundedRectangle(box, 1);
        if (button.getToggleState()) {
            Path tick;
            tick.startNewSubPath(box.getX() + 2.7f, box.getCentreY());
            tick.lineTo(box.getX() + 5.2f, box.getBottom() - 3);
            tick.lineTo(box.getRight() - 2, box.getY() + 2.5f);
            g.setColour(strip);
            g.strokePath(tick, PathStrokeType(1.4f));
        }
        g.setFont(plex(14));
        g.setColour(ink);
        g.drawText(button.getButtonText(), 20, 0, button.getWidth() - 20, button.getHeight(), Justification::centredLeft);
    }
};

class Rotary final : public Slider {
public:
    Rotary(String title, String unit, Colour colour, bool compact = false)
        : caption(std::move(title)), suffix(std::move(unit)), accent(colour), small(compact) {
        setTitle(caption);
        setSliderStyle(RotaryVerticalDrag);
        setTextBoxStyle(NoTextBox, false, 0, 0);
        setRotaryParameters(degreesToRadians(225.0f), degreesToRadians(495.0f), true);
        setMouseDragSensitivity(250);
        setVelocityModeParameters(0.5, 1, 0.0, true, ModifierKeys::shiftModifier);
        setWantsKeyboardFocus(true);
    }

    void paint(Graphics& g) override {
        const auto width = static_cast<float>(getWidth());
        const float cx = small ? 21.0f : width * 0.5f;
        const float cy = small ? 21.0f : 65.0f;
        const float radius = small ? 19.5f : 36.5f;
        const float dial = small ? 15.0f : 29.0f;
        const float start = degreesToRadians(225.0f);
        const float end = degreesToRadians(495.0f);
        const float angle = start + (end - start) * static_cast<float>(valueToProportionOfLength(getValue()));
        const auto arc = [&](float finish, Colour colour) {
            Path path;
            path.addCentredArc(cx, cy, radius, radius, 0, start, finish, true);
            g.setColour(colour);
            g.strokePath(path, PathStrokeType(small ? 2.5f : 4.8f));
        };

        arc(end, border);
        if (angle > start) arc(angle, accent);
        g.setColour(Colour(0xff393f41));
        g.fillEllipse(cx - dial, cy - dial, dial * 2, dial * 2);
        if (hasKeyboardFocus(false)) {
            g.setColour(ink);
            g.drawEllipse(cx - dial, cy - dial, dial * 2, dial * 2, 1);
        }
        g.setColour(ink);
        Path marker;
        marker.startNewSubPath(cx + std::sin(angle) * dial * 0.38f, cy - std::cos(angle) * dial * 0.38f);
        marker.lineTo(cx + std::sin(angle) * dial * 0.78f, cy - std::cos(angle) * dial * 0.78f);
        g.strokePath(marker, PathStrokeType(2.8f, PathStrokeType::curved, PathStrokeType::rounded));

        const double value = getValue();
        const auto precision = std::abs(value - std::round(value)) < 0.005 ? 0
            : (caption == "Attack" && value < 1 ? 2 : 1);
        const auto label = (precision==0 ? String(roundToInt(value)) : String(value, precision)) + suffix;
        const int x = small ? 52 : 0;
        const auto justification = small ? Justification::centredLeft : Justification::centred;
        g.setFont(plex(small ? 13.0f : 15.0f, true));
        g.drawText(caption, x, 0, getWidth() - x, 18, justification);
        g.setFont(plex(small ? 13.0f : 15.0f));
        g.drawText(label, x, small ? 20 : 104, getWidth() - x, 19, justification);
    }

private:
    String caption, suffix;
    Colour accent;
    bool small;
};

class Editor final : public AudioProcessorEditor, private Timer {
public:
    explicit Editor(Processor& processor)
        : AudioProcessorEditor(processor), proc(processor), scope(processor),
          style(*proc.state.getParameter("style"), [this](float) { refresh(); }),
          source(*proc.state.getParameter("external"), [this](float) { refresh(); }),
          bypassState(*proc.state.getParameter("bypass"), [this](float on) {
              if (on > 0.5f) releaseListen();
              refresh();
          }) {
        setLookAndFeel(&look);
        addAndMakeVisible(scope);
        setupLabel(brand, "Condense", 18, true);
        setupLabel(autoDb, {}, 14, true, blue);
        setupLabel(hpValue, {}, 14);
        setupLabel(lpValue, {}, 14);
        setupLabel(bus, {}, 13, false, muted);
        setupLabel(footer, String::fromUTF8("Drag vertically to adjust · Shift for fine control · Double-click to reset"), 13, false, muted);

        prev.setName("Preset arrow");
        next.setName("Preset arrow");
        bypass.setName("Bypass");
        listen.setName("Listen");
        prev.setTooltip("Previous preset");
        next.setTooltip("Next preset");
        for (auto* button : {&prev, &next, &bypass, &freeze, &drawerButton, &internal, &external, &listen, &autoGain})
            addAndMakeVisible(*button);
        for (int i = 0; i < proc.getNumPrograms(); ++i)
            preset.addItem(proc.getProgramName(i), i + 1);
        addAndMakeVisible(preset);
        preset.onChange = [this] {
            if (const auto index = preset.getSelectedItemIndex(); index >= 0)
                selectPreset(index);
        };
        prev.onClick = [this] { stepPreset(-1); };
        next.onClick = [this] { stepPreset(1); };

        const StringArray names{"VCA", "FET", "Optical", "Vari-Mu"};
        for (int i = 0; i < 4; ++i) {
            styles[i].setButtonText(names[i]);
            styles[i].setConnectedEdges((i > 0 ? Button::ConnectedOnLeft : 0)
                                       | (i < 3 ? Button::ConnectedOnRight : 0));
            styles[i].onClick = [this, i] { style.setValueAsCompleteGesture(static_cast<float>(i)); };
            addAndMakeVisible(styles[i]);
        }

        attachKnob(0, "threshold", "Threshold", " dB", orange);
        attachKnob(1, "ratio", "Ratio", ":1");
        attachKnob(2, "attack", "Attack", " ms");
        attachKnob(3, "release", "Release", " ms");
        attachKnob(4, "mix", "Mix", " %");
        attachKnob(5, "makeup", "Makeup", " dB");
        attachKnob(6, "output", "Output", " dB");
        attachKnob(7, "knee", "Knee", " dB", blue, true);
        attachKnob(8, "range", "Range", " dB", blue, true);

        autoGain.setClickingTogglesState(true);
        bypass.setClickingTogglesState(true);
        autoAttachment = std::make_unique<ButtonAttachment>(proc.state, "autoGain", autoGain);
        bypassAttachment = std::make_unique<ButtonAttachment>(proc.state, "bypass", bypass);
        hpToggleAttachment = std::make_unique<ButtonAttachment>(proc.state, "hpOn", hpOn);
        lpToggleAttachment = std::make_unique<ButtonAttachment>(proc.state, "lpOn", lpOn);
        internal.setConnectedEdges(Button::ConnectedOnRight);
        external.setConnectedEdges(Button::ConnectedOnLeft);
        internal.onClick = [this] { source.setValueAsCompleteGesture(0.0f); };
        external.onClick = [this] { source.setValueAsCompleteGesture(1.0f); };
        drawerButton.onClick = [this] {
            drawerOpen = !drawerOpen;
            if (!drawerOpen) releaseListen();
            setSize(1000, drawerOpen ? 706 : 647);
            showDrawer();
            refresh();
        };
        freeze.onClick = [this] {
            frozen = !frozen;
            scope.setFrozen(frozen);
            freeze.setToggleState(frozen, dontSendNotification);
            freeze.setButtonText(frozen ? "Resume" : "Freeze");
        };
        listen.onStateChange = [this] {
            if (listen.isDown()) startListen();
            else releaseListen();
        };
        addAndMakeVisible(hpOn);
        addAndMakeVisible(lpOn);
        setupFilter(hp, "HP cutoff");
        setupFilter(lp, "LP cutoff");
        hpAttachment = std::make_unique<SliderAttachment>(proc.state, "hp", hp);
        lpAttachment = std::make_unique<SliderAttachment>(proc.state, "lp", lp);

        style.sendInitialUpdate();
        source.sendInitialUpdate();
        bypassState.sendInitialUpdate();
        refresh();
        showDrawer();
        setSize(1000, 647);
        startTimerHz(30);
    }

    ~Editor() override {
        stopTimer();
        releaseListen();
        setLookAndFeel(nullptr);
    }

    void visibilityChanged() override {
        if (!isShowing()) releaseListen();
    }

    void paint(Graphics& g) override {
        g.fillAll(graphite);
        g.setColour(strip);
        g.fillRect(0, 303, 1000, 52);
        g.fillRect(0, 611, 1000, getHeight() - 611);
        if (drawerOpen) {
            g.setColour(Colour(0xff202425));
            g.fillRect(0, 611, 1000, 59);
        }
        g.setColour(border);
        g.drawHorizontalLine(540, 24, 976);
        g.setFont(plex(14));
        drawGroup(g, 24, 285, "Compression");
        drawGroup(g, 305, 565, "Timing");
        drawGroup(g, 585, 976, "Blend & level");
    }

    void resized() override {
        brand.setBounds(24, 7, 150, 34);
        prev.setBounds(341, 8, 32, 32);
        preset.setBounds(385, 9, 230, 31);
        next.setBounds(627, 8, 32, 32);
        bypass.setBounds(899, 9, 77, 31);
        scope.setBounds(0, 48, 1000, 255);
        for (int i = 0; i < 4; ++i) styles[i].setBounds(24 + i * 75, 314, i == 3 ? 79 : 76, 31);
        freeze.setBounds(895, 314, 81, 31);
        constexpr int centres[]{89, 219, 370, 500, 650, 781, 911};
        for (int i = 0; i < 7; ++i) knobs[i]->setBounds(centres[i] - 60, 405, 120, 124);
        knobs[7]->setBounds(24, 555, 130, 45);
        knobs[8]->setBounds(180, 555, 138, 45);
        autoGain.setBounds(336, 561, 92, 31);
        autoDb.setBounds(451, 561, 80, 31);
        drawerButton.setBounds(742, 561, 234, 31);
        internal.setBounds(24, 625, 80, 31);
        external.setBounds(103, 625, 83, 31);
        bus.setBounds(236, 625, 145, 31);
        hpOn.setBounds(391, 625, 45, 31);
        hp.setBounds(436, 630, 94, 22);
        hpValue.setBounds(535, 625, 78, 31);
        lpOn.setBounds(653, 625, 45, 31);
        lp.setBounds(697, 630, 94, 22);
        lpValue.setBounds(795, 625, 82, 31);
        listen.setBounds(908, 625, 68, 31);
        footer.setBounds(24, getHeight() - 36, 840, 36);
    }

private:
    using SliderAttachment = AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = AudioProcessorValueTreeState::ButtonAttachment;

    void setupLabel(Label& label, const String& content, float size, bool bold = false, Colour colour = ink) {
        label.setText(content, dontSendNotification);
        label.setFont(plex(size, bold));
        label.setColour(Label::textColourId, colour);
        label.setBorderSize(BorderSize<int>(0));
        addAndMakeVisible(label);
    }

    void setupFilter(Slider& slider, const String& title) {
        slider.setTitle(title);
        slider.setSliderStyle(Slider::LinearHorizontal);
        slider.setTextBoxStyle(Slider::NoTextBox, false, 0, 0);
        addAndMakeVisible(slider);
    }

    void attachKnob(int index, const char* id, const char* title, const char* unit,
                    Colour colour = blue, bool compact = false) {
        auto knob = std::make_unique<Rotary>(title, unit, colour, compact);
        auto& param = *proc.state.getParameter(id);
        addAndMakeVisible(*knob);
        knobAttachments[index] = std::make_unique<SliderAttachment>(proc.state, id, *knob);
        knob->setDoubleClickReturnValue(true, param.convertFrom0to1(param.getDefaultValue()));
        knobs[index] = std::move(knob);
    }

    void drawGroup(Graphics& g, int x, int end, const String& title) {
        g.setColour(border);
        g.drawHorizontalLine(371, static_cast<float>(x), static_cast<float>(end));
        g.setColour(muted);
        g.drawText(title, x, 376, end - x, 22, Justification::centredLeft);
    }

    void showDrawer() {
        for (auto* component : std::array<Component*, 10>{
                 &internal, &external, &bus, &hpOn, &hp, &hpValue, &lpOn, &lp, &lpValue, &listen})
            component->setVisible(drawerOpen);
    }

    void selectPreset(int index) {
        releaseListen();
        proc.loadPreset(index);
        refresh();
    }
    void stepPreset(int increment) {
        const int count = proc.getNumPrograms();
        selectPreset((proc.getCurrentProgram() + count + increment) % count);
    }

    void startListen() {
        if (!drawerOpen || proc.params().bypass || listening)
            return;
        proc.monitoring = listening = true;
    }

    void releaseListen() {
        proc.monitoring = listening = false;
    }

    void refresh() {
        const auto values = proc.params();
        const bool connected = proc.sideConnected();
        // A modified preset is shown as free text, which leaves no item selected: choosing
        // its name in the menu then counts as a change and reloads it. Touch the box only
        // when the title changes, or a refresh could discard a choice still being delivered.
        const int current = proc.getCurrentProgram();
        const bool modified = proc.presetModified();
        const auto title = proc.getProgramName(current) + (modified ? String::fromUTF8(" · edited") : String{});
        if (title != presetTitle) {
            presetTitle = title;
            if (modified) preset.setText(title, dontSendNotification);
            else preset.setSelectedId(current + 1, dontSendNotification);
        }
        for (int i = 0; i < 4; ++i) styles[i].setToggleState(i == values.style, dontSendNotification);
        internal.setToggleState(!values.external, dontSendNotification);
        external.setToggleState(values.external, dontSendNotification);
        bus.setText(connected ? "Bus connected" : "No external bus", dontSendNotification);
        bypass.setButtonText(values.bypass ? "Bypassed" : "Bypass");
        listen.setEnabled(!values.bypass && (!values.external || connected));
        listen.setToggleState(values.listen && !values.bypass, dontSendNotification);
        if (values.bypass || (values.external && !connected)) releaseListen();

        String summary = values.external && !connected ? "No external bus" : values.external ? String::fromUTF8("Side Chain · External") : String::fromUTF8("Side Chain · Internal");
        if (values.hpOn) summary += String::fromUTF8(" · HP ") + String(roundToInt(values.hp));
        if (values.lpOn) summary += String::fromUTF8(" · LP ") + String(roundToInt(values.lp));
        drawerButton.setButtonText(summary + (drawerOpen ? String::fromUTF8(" ▴") : String::fromUTF8(" ▾")));
        drawerButton.setTooltip(values.external && !connected ? "No external bus" : String{});
        hpValue.setText(String(roundToInt(values.hp)) + " Hz", dontSendNotification);
        lpValue.setText(String(roundToInt(values.lp)) + " Hz", dontSendNotification);
        const auto gain = scope.autoDb();
        autoDb.setText((gain >= 0 ? "+" : "") + String(gain, 1) + " dB", dontSendNotification);
    }

    void timerCallback() override { refresh(); }

    Processor& proc;
    PanelLook look;
    Scope scope;
    Label brand, autoDb, hpValue, lpValue, bus, footer;
    TextButton prev{String::fromUTF8("‹")}, next{String::fromUTF8("›")}, bypass{"Bypass"}, freeze{"Freeze"}, drawerButton;
    TextButton internal{"Internal"}, external{"External"}, listen{"Listen"}, autoGain{"Auto Gain"};
    ToggleButton hpOn{"HP"}, lpOn{"LP"};
    ComboBox preset;
    String presetTitle;
    Slider hp, lp;
    std::array<TextButton, 4> styles;
    std::array<std::unique_ptr<Rotary>, 9> knobs;
    std::array<std::unique_ptr<SliderAttachment>, 9> knobAttachments;
    std::unique_ptr<SliderAttachment> hpAttachment, lpAttachment;
    std::unique_ptr<ButtonAttachment> bypassAttachment, autoAttachment, hpToggleAttachment, lpToggleAttachment;
    ParameterAttachment style, source, bypassState;
    bool drawerOpen = false, frozen = false, listening = false;
};
} // namespace

juce::AudioProcessorEditor* makeEditor(Processor& processor) {
    return new Editor(processor);
}
} // namespace condense
