#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Processor.h"

namespace condense {
juce::AudioProcessorEditor* makeEditor(Processor&);
}
