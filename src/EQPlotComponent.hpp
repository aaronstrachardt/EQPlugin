#pragma once

#include "PluginProcessor.hpp"
#include "dsp/filter/FilterDesign.hpp"
#include "juce_events/juce_events.h"
#include "juce_graphics/juce_graphics.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <vector>

class EQPlotComponent : public juce::Component, private juce::Timer {
public:
  explicit EQPlotComponent(juce::AudioProcessorValueTreeState &apvts,
                           EQPluginAudioProcessor &processor,
                           double sampleRate = 48000.0);
  ~EQPlotComponent() override { stopTimer(); }

  void paint(juce::Graphics &g) override;
  void setSampleRate(double sampleRate) { sampleRate_ = sampleRate; }

  void mouseDown(const juce::MouseEvent &e) override;
  void mouseDrag(const juce::MouseEvent &e) override;
  void mouseUp(const juce::MouseEvent &e) override;
  void mouseWheelMove(const juce::MouseEvent &e,
                      const juce::MouseWheelDetails &wheel) override;

private:
  EQPluginAudioProcessor &processor_;
  std::array<float, EQPluginAudioProcessor::kFftSize> fftScratchWindow_{};
  juce::Path spectrumPath_;

  struct BandNode {
    bool enabled = false;
    int type = 4;
    float freq = 1000.0f;
    float gain = 0.0f;
    float q = 0.707f;
  };

  juce::Rectangle<float> getPlotArea() const;
  juce::Point<float> getNodePosition(int bandIndex,
                                     juce::Rectangle<float> area) const;
  void showFilterTypeMenu(int bandIndex);
  bool bandUsesGain(int type) const;

  void timerCallback() override;
  float freqToX(float freq, juce::Rectangle<float> area) const;
  float dbToY(float db, juce::Rectangle<float> area) const;
  void rebuildCurve(juce::Rectangle<float> area);
  void rebuildSpectrum(juce::Rectangle<float> area);

  juce::AudioProcessorValueTreeState &apvts_;
  double sampleRate_;
  std::vector<filter::BiquadCoefficients> sections_;
  juce::Path curvePath_;

  static constexpr int kBands = 8;
  static constexpr int kCurveSteps = 256;
  static constexpr float minFreq_ = 20.0f;
  static constexpr float maxFreq_ = 20000.0f;
  static constexpr float minDb_ = -24.0f;
  static constexpr float maxDb_ = 24.0f;

  std::array<BandNode, kBands> nodes_{};
  int draggedBand_ = -1;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EQPlotComponent)
};
