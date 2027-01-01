#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "Engine.h"

namespace condense {
class Processor;
class Scope final : public juce::Component, private juce::Timer {
public:
    explicit Scope(Processor&);
    ~Scope() override;
    void setFrozen(bool b) { frozen = b; }
    float autoDb() const { return latest.autoDb; }
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
private:
    void timerCallback() override;
    void endGesture();
    Processor& processor;
    std::array<Meter,400> history{};
    Meter latest;
    size_t cursor = 0;
    bool frozen = false, dragging = false;
};
}
