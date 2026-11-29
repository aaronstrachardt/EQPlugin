#include "PluginEditor.hpp"
#include "BandRowComponent.hpp"
#include "EQPlotComponent.hpp"
#include "PluginProcessor.hpp"
#include "Theme.hpp"
#include "juce_graphics/juce_graphics.h"
#include <cstddef>
#include <memory>

EQPluginAudioProcessorEditor::EQPluginAudioProcessorEditor(
    EQPluginAudioProcessor &eqProcessor)
    : AudioProcessorEditor(&eqProcessor), processor_(eqProcessor) {
  for (int i = 0; i < static_cast<int>(bandRows_.size()); ++i) {
    bandRows_[static_cast<size_t>(i)] =
        std::make_unique<BandRowComponent>(processor_.getApvts(), i);
    addAndMakeVisible(*bandRows_[static_cast<size_t>(i)]);
  }
  const double initialSr =
      processor_.getSampleRate() > 0.0 ? processor_.getSampleRate() : 48000.0;
  eqPlot_ = std::make_unique<EQPlotComponent>(processor_.getApvts(), processor_,
                                              initialSr);
  addAndMakeVisible(*eqPlot_);

  setLookAndFeel(&lookAndFeel_);
  setSize(Theme::Metrics::editorWidth, Theme::Metrics::editorHeight);
}

EQPluginAudioProcessorEditor::~EQPluginAudioProcessorEditor() {
  setLookAndFeel(nullptr);
}

void EQPluginAudioProcessorEditor::paint(juce::Graphics &g) {
  Theme::drawBackground(g, getLocalBounds().toFloat());
}

void EQPluginAudioProcessorEditor::resized() {
  namespace Metrics = Theme::Metrics;

  auto bounds = getLocalBounds().reduced(Metrics::editorPadding);

  sidebarBounds_ = bounds.removeFromRight(Metrics::sidebarWidth);
  bounds.removeFromRight(Metrics::panelGap);
  plotBounds_ = bounds;

  auto rowArea = sidebarBounds_;
  const int rowHeight = (rowArea.getHeight() + Metrics::rowGap) /
                            static_cast<int>(bandRows_.size()) -
                        Metrics::rowGap;

  for (auto &row : bandRows_) {
    row->setBounds(rowArea.removeFromTop(rowHeight));
    rowArea.removeFromTop(Metrics::rowGap);
  }

  eqPlot_->setBounds(plotBounds_);
}
