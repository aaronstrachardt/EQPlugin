#pragma once

#include "BandRowComponent.hpp"
#include "EQPlotComponent.hpp"
#include "PluginProcessor.hpp"
#include "Theme.hpp"
#include "juce_graphics/juce_graphics.h"
#include <array>
#include <memory>

class EQPluginAudioProcessorEditor : public juce::AudioProcessorEditor {
public:
  explicit EQPluginAudioProcessorEditor(EQPluginAudioProcessor &);
  ~EQPluginAudioProcessorEditor() override;

  void paint(juce::Graphics &) override;
  void resized() override;

private:
  EQPluginAudioProcessor &processor_;
  Theme::LookAndFeel lookAndFeel_;
  juce::Rectangle<int> plotBounds_;
  juce::Rectangle<int> sidebarBounds_;
  std::array<std::unique_ptr<BandRowComponent>, 8> bandRows_;
  std::unique_ptr<EQPlotComponent> eqPlot_;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EQPluginAudioProcessorEditor)
};
