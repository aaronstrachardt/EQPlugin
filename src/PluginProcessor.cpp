#include "PluginProcessor.hpp"

#include "PluginEditor.hpp"
#include "dsp/eq/ParametricEQ.hpp"
#include "dsp/filter/FilterDesign.hpp"
#include "juce_audio_processors/juce_audio_processors.h"
#include "juce_audio_processors_headless/juce_audio_processors_headless.h"
#include "juce_core/juce_core.h"

#include <algorithm>
#include <cstddef>
#include <format>
#include <memory>
#include <span>
#include <string>

//==============================================================================
// Parameters. Register controls and cache their values.

static juce::AudioProcessorValueTreeState::ParameterLayout
createParameterLayout() {
  juce::AudioProcessorValueTreeState::ParameterLayout layout;

  constexpr int numBands = 8;
  constexpr std::array<float, numBands> defaultFreqs{
      60.0f, 150.0f, 350.0f, 800.0f, 1800.0f, 4000.0f, 8000.0f, 12000.0f};

  auto freqAttrs =
      juce::AudioParameterFloatAttributes()
          .withStringFromValueFunction([](float v, int) -> juce::String {
            if (v >= 1000.0f) {
              return std::format("{:.2f} kHz", v / 1000.0f);
            }
            return std::format("{:.0f} Hz", v);
          })
          .withValueFromStringFunction([](const juce::String &text) -> float {
            auto val = text.getFloatValue();
            return text.containsIgnoreCase("k") ? val * 1000.0f : val;
          });

  auto gainAttrs =
      juce::AudioParameterFloatAttributes().withStringFromValueFunction(
          [](float v, int) -> juce::String {
            return std::format("{:+.1f} dB", v);
          });

  auto qAttrs =
      juce::AudioParameterFloatAttributes().withStringFromValueFunction(
          [](float v, int) -> juce::String {
            return std::format("{:.2f}", v);
          });

  auto hzRange = juce::NormalisableRange<float>{20.0f, 20000.0f};
  hzRange.setSkewForCentre(1000.0f);

  auto qRange = juce::NormalisableRange<float>{0.1f, 18.0f};
  qRange.setSkewForCentre(0.707f);

  auto gainRange = juce::NormalisableRange<float>{-24.0f, 24.0f};

  const juce::StringArray filterTypes{"Lowpass",   "Highpass", "Bandpass",
                                      "Notch",     "Peaking",  "LowShelf",
                                      "HighShelf", "Allpass"};

  for (int i = 0; i < numBands; ++i) {
    const auto idPrefix = "band" + std::to_string(i);
    const auto namePrefix = "Band " + std::to_string(i + 1);

    auto group = std::make_unique<juce::AudioProcessorParameterGroup>(
        idPrefix, namePrefix, " | ");

    group->addChild(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{idPrefix + "Enabled", 1}, namePrefix + " Enabled",
        false));

    group->addChild(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{idPrefix + "Type", 1}, namePrefix + " Type",
        filterTypes, 4));

    group->addChild(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{idPrefix + "Freq", 1}, namePrefix + "Freq", hzRange,
        defaultFreqs[static_cast<size_t>(i)], freqAttrs));

    group->addChild(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{idPrefix + "Q", 1}, namePrefix + " Q", qRange, 0.707f,
        qAttrs));

    group->addChild(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{idPrefix + "Gain", 1}, namePrefix + " Gain",
        gainRange, 0.0f, gainAttrs));

    group->addChild(std::make_unique<juce::AudioParameterInt>(
        juce::ParameterID{idPrefix + "Order", 1}, namePrefix + " Order", 1, 8,
        2));

    layout.add(std::move(group));
  }

  return layout;
}

EQPluginAudioProcessor::EQPluginAudioProcessor()
    : AudioProcessor(
          BusesProperties()
              .withInput("Input", juce::AudioChannelSet::stereo(), true)
              .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts_(*this, nullptr, "PARAMS", createParameterLayout()) {
  for (size_t i = 0; i < numBands; ++i) {
    const auto prefix = "band" + std::to_string(i);
    auto &p = bandParams_[i];

    p.enabled = apvts_.getRawParameterValue(prefix + "Enabled");
    p.type = apvts_.getRawParameterValue(prefix + "Type");
    p.freq = apvts_.getRawParameterValue(prefix + "Freq");
    p.q = apvts_.getRawParameterValue(prefix + "Q");
    p.gain = apvts_.getRawParameterValue(prefix + "Gain");
    p.order = apvts_.getRawParameterValue(prefix + "Order");
  }
}

EQPluginAudioProcessor::~EQPluginAudioProcessor() = default;

//==============================================================================
// Audio. Apply the band, then filter the buffer.

void EQPluginAudioProcessor::prepareToPlay(double sampleRate,
                                           int samplesPerBlock) {
  juce::ignoreUnused(samplesPerBlock);

  const auto channelCount = static_cast<std::size_t>(
      std::max(getTotalNumInputChannels(), getTotalNumOutputChannels()));

  eqs_.clear();
  eqs_.reserve(channelCount);
  for (std::size_t channel = 0; channel < channelCount; ++channel) {
    eqs_.emplace_back(sampleRate);
    eqs_.back().setSmoothingTime(0.03);
  }
}

void EQPluginAudioProcessor::releaseResources() {}

void EQPluginAudioProcessor::processBlock(juce::AudioBuffer<float> &buffer,
                                          juce::MidiBuffer &midi) {
  juce::ignoreUnused(midi);
  juce::ScopedNoDenormals noDenormals;

  if (!eqs_.empty()) {
    const double maxFreq = getSampleRate() * 0.49;

    for (std::size_t i = 0; i < numBands; ++i) {
      const auto &p = bandParams_[i];

      ParametricEQ<float>::Band band;
      band.bypassed = p.enabled->load(std::memory_order_relaxed) < 0.5f;
      band.filter_type = static_cast<filter::FilterType>(
          static_cast<int>(p.type->load(std::memory_order_relaxed) + 0.5f));
      band.order =
          static_cast<int>(p.order->load(std::memory_order_relaxed) + 0.5f);
      band.cutoff_frequency =
          std::min(static_cast<double>(p.freq->load(std::memory_order_relaxed)),
                   maxFreq);
      band.q = p.q->load(std::memory_order_relaxed);
      band.db_gain = p.gain->load(std::memory_order_relaxed);

      for (auto &eq : eqs_) {
        eq.setBand(i, band);
      }
    }
  }

  const auto numSamples = static_cast<std::size_t>(buffer.getNumSamples());
  const int numChannels = buffer.getNumChannels();

  for (int channel = 0; channel < numChannels; ++channel) {
    const auto index = static_cast<std::size_t>(channel);
    if (index >= eqs_.size()) {
      break;
    }

    auto *samples = buffer.getWritePointer(channel);
    eqs_[index].process(std::span<const float>(samples, numSamples),
                        std::span<float>(samples, numSamples));
  }
  pushNextAudioBlock(buffer);
}

// Im Audio-Thread am Ende von processBlock() aufrufen:
void EQPluginAudioProcessor::pushNextAudioBlock(
    const juce::AudioBuffer<float> &buffer) noexcept {
  const int numSamples = buffer.getNumSamples();
  const int numChannels = buffer.getNumChannels();
  if (numSamples == 0 || numChannels == 0) {
    return;
  }

  const auto scope = abstractFifo_.write(numSamples);
  const float *left = buffer.getReadPointer(0);
  const float *right = numChannels > 1 ? buffer.getReadPointer(1) : nullptr;

  auto writeRange = [&](int startIndex, int blockSize, int srcOffset) {
    for (int i = 0; i < blockSize; ++i) {
      const float l = left[srcOffset + i];
      const float r = right != nullptr ? right[srcOffset + i] : l;
      fifoBuffer_[static_cast<std::size_t>(startIndex + i)] = 0.5f * (l + r);
    }
  };

  if (scope.blockSize1 > 0) {
    writeRange(scope.startIndex1, scope.blockSize1, 0);
  }
  if (scope.blockSize2 > 0) {
    writeRange(scope.startIndex2, scope.blockSize2, scope.blockSize1);
  }
}

// Im GUI-Thread (timerCallback) aufrufen:
bool EQPluginAudioProcessor::pullAndProcessSpectrum(
    std::array<float, kFftSize> &scratchWindow) noexcept {
  const int ready = abstractFifo_.getNumReady();
  if (ready < kFftSize) {
    return false;
  }

  // Falls mehrere Blöcke aufgelaufen sind, ältere überspringen und nur die
  // neuesten 2048 lesen
  const int toSkip = ready - kFftSize;
  if (toSkip > 0) {
    abstractFifo_.finishedRead(toSkip);
  }

  const auto scope = abstractFifo_.read(kFftSize);
  if (scope.blockSize1 > 0) {
    std::copy_n(fifoBuffer_.begin() + scope.startIndex1, scope.blockSize1,
                scratchWindow.begin());
  }
  if (scope.blockSize2 > 0) {
    std::copy_n(fifoBuffer_.begin() + scope.startIndex2, scope.blockSize2,
                scratchWindow.begin() + scope.blockSize1);
  }

  spectrumAnalyzer_.processFrame(scratchWindow);
  return true;
}

//==============================================================================
// Editor. The window the host opens.

juce::AudioProcessorEditor *EQPluginAudioProcessor::createEditor() {
  // return new juce::GenericAudioProcessorEditor(*this);
  return new EQPluginAudioProcessorEditor(*this);
}

//==============================================================================
// Host configuration. Required overrides. Rarely changed.

bool EQPluginAudioProcessor::isBusesLayoutSupported(
    const BusesLayout &layouts) const {
  const auto &output = layouts.getMainOutputChannelSet();
  if (output != juce::AudioChannelSet::mono() &&
      output != juce::AudioChannelSet::stereo()) {
    return false;
  }
  return layouts.getMainInputChannelSet() == output;
}

bool EQPluginAudioProcessor::hasEditor() const { return true; }

const juce::String EQPluginAudioProcessor::getName() const {
  return JucePlugin_Name;
}

bool EQPluginAudioProcessor::acceptsMidi() const { return false; }

bool EQPluginAudioProcessor::producesMidi() const { return false; }

double EQPluginAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int EQPluginAudioProcessor::getNumPrograms() { return 1; }

int EQPluginAudioProcessor::getCurrentProgram() { return 0; }

void EQPluginAudioProcessor::setCurrentProgram(int index) {
  juce::ignoreUnused(index);
}

const juce::String EQPluginAudioProcessor::getProgramName(int index) {
  juce::ignoreUnused(index);
  return {};
}

void EQPluginAudioProcessor::changeProgramName(int index,
                                               const juce::String &newName) {
  juce::ignoreUnused(index, newName);
}

void EQPluginAudioProcessor::getStateInformation(juce::MemoryBlock &destData) {
  juce::ignoreUnused(destData);
}

void EQPluginAudioProcessor::setStateInformation(const void *data,
                                                 int sizeInBytes) {
  juce::ignoreUnused(data, sizeInBytes);
}

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() {
  return new EQPluginAudioProcessor();
}
