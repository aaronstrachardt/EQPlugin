#pragma once
#include "juce_core/system/juce_PlatformDefs.h"
#include "juce_graphics/juce_graphics.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include <memory>

class BandRowComponent : public juce::Component {
public:
  BandRowComponent(juce::AudioProcessorValueTreeState &apvts, int bandIndex);
  ~BandRowComponent() override = default;

  void paint(juce::Graphics &g) override;
  void resized() override;

private:
  using APVTS = juce::AudioProcessorValueTreeState;

  int bandIndex_;

  juce::ToggleButton enabledButton_;
  juce::ComboBox typeBox_;
  juce::Slider freqSlider_;
  juce::Slider gainSlider_;
  juce::Slider qSlider_;
  juce::ComboBox orderBox_;

  std::unique_ptr<APVTS::ButtonAttachment> enabledAttachment_;
  std::unique_ptr<APVTS::ComboBoxAttachment> typeAttachment_;
  std::unique_ptr<APVTS::SliderAttachment> freqAttachment_;
  std::unique_ptr<APVTS::SliderAttachment> gainAttachment_;
  std::unique_ptr<APVTS::SliderAttachment> qAttachment_;
  std::unique_ptr<APVTS::ComboBoxAttachment> orderAttachment_;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BandRowComponent)
};