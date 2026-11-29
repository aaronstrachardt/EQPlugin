#pragma once

#include "juce_core/juce_core.h"
#include <dsp/eq/ParametricEQ.hpp>
#include <dsp/util/SpectrumAnalyzer.hpp>
#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <vector>

class EQPluginAudioProcessor : public juce::AudioProcessor {
public:
  EQPluginAudioProcessor();
  ~EQPluginAudioProcessor() override;

  void prepareToPlay(double sampleRate, int samplesPerBlock) override;
  void releaseResources() override;
  bool isBusesLayoutSupported(const BusesLayout &layouts) const override;

  void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

  juce::AudioProcessorEditor *createEditor() override;
  juce::AudioProcessorValueTreeState &getApvts() { return apvts_; }

  static constexpr int kFftSize = 2048;
  static constexpr int kFifoSize = kFftSize * 4;

  void pushNextAudioBlock(const juce::AudioBuffer<float> &buffer) noexcept;
  bool
  pullAndProcessSpectrum(std::array<float, kFftSize> &scratchWindow) noexcept;
  [[nodiscard]] std::span<const float, dsp::SpectrumAnalyzer<kFftSize>::numBins>
  getSpectrumMagnitudesDb() const noexcept {
    return spectrumAnalyzer_.getMagnitudesDb();
  }

  bool hasEditor() const override;

  const juce::String getName() const override;

  bool acceptsMidi() const override;
  bool producesMidi() const override;
  double getTailLengthSeconds() const override;

  int getNumPrograms() override;
  int getCurrentProgram() override;
  void setCurrentProgram(int index) override;
  const juce::String getProgramName(int index) override;
  void changeProgramName(int index, const juce::String &newName) override;

  void getStateInformation(juce::MemoryBlock &destData) override;
  void setStateInformation(const void *data, int sizeInBytes) override;

private:
  std::vector<ParametricEQ<float>> eqs_;
  juce::AudioProcessorValueTreeState apvts_;
  juce::AbstractFifo abstractFifo_{kFifoSize};
  std::array<float, kFifoSize> fifoBuffer_{};
  dsp::SpectrumAnalyzer<kFftSize> spectrumAnalyzer_;

  struct BandParamPointers {
    std::atomic<float> *enabled = nullptr;
    std::atomic<float> *type = nullptr;
    std::atomic<float> *freq = nullptr;
    std::atomic<float> *q = nullptr;
    std::atomic<float> *gain = nullptr;
    std::atomic<float> *order = nullptr;
  };

  static constexpr int numBands = 8;
  std::array<BandParamPointers, numBands> bandParams_;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EQPluginAudioProcessor)
};
