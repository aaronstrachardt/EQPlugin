#include "BandRowComponent.hpp"
#include "Theme.hpp"
#include "juce_audio_processors/juce_audio_processors.h"
#include "juce_core/juce_core.h"
#include "juce_graphics/juce_graphics.h"
#include "juce_gui_basics/juce_gui_basics.h"
#include <algorithm>
#include <memory>
#include <string>

BandRowComponent::BandRowComponent(juce::AudioProcessorValueTreeState &apvts,
                                   int bandIndex)
    : bandIndex_(bandIndex) {
  const auto prefix = "band" + std::to_string(bandIndex);

  // Enabled Button Design
  enabledButton_.setButtonText(std::to_string(bandIndex + 1));

  addAndMakeVisible(enabledButton_);
  enabledAttachment_ = std::make_unique<APVTS::ButtonAttachment>(
      apvts, prefix + "Enabled", enabledButton_);

  // Filter Type Design
  const juce::StringArray filterTypes{"Lowpass",   "Highpass", "Bandpass",
                                      "Notch",     "Peaking",  "LowShelf",
                                      "HighShelf", "Allpass"};
  typeBox_.addItemList(filterTypes, 1);
  addAndMakeVisible(typeBox_);
  typeAttachment_ = std::make_unique<APVTS::ComboBoxAttachment>(
      apvts, prefix + "Type", typeBox_);

  // Compact Slider for Freq, Gain, Q
  auto setupCompactSlider = [this](juce::Slider &slider) {
    slider.setSliderStyle(juce::Slider::LinearBar);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 20);
    addAndMakeVisible(slider);

    // gray if not enabled
    auto updateRowAlpha = [this] {
      const bool active = enabledButton_.getToggleState();
      const float alpha = active ? 1.0f : Theme::Metrics::disabledRowAlpha;
      typeBox_.setAlpha(alpha);
      freqSlider_.setAlpha(alpha);
      gainSlider_.setAlpha(alpha);
      qSlider_.setAlpha(alpha);

      // order only matters for lowpass and highpass
      const int type = typeBox_.getSelectedItemIndex();
      const bool usesOrder = type == 0 || type == 1;
      orderBox_.setEnabled(usesOrder);
      orderBox_.setAlpha(usesOrder ? alpha : Theme::Metrics::disabledRowAlpha);
    };

    enabledButton_.onStateChange = updateRowAlpha;
    typeBox_.onChange = updateRowAlpha;
    updateRowAlpha();
  };

  setupCompactSlider(freqSlider_);
  setupCompactSlider(gainSlider_);
  setupCompactSlider(qSlider_);

  freqAttachment_ = std::make_unique<APVTS::SliderAttachment>(
      apvts, prefix + "Freq", freqSlider_);
  gainAttachment_ = std::make_unique<APVTS::SliderAttachment>(
      apvts, prefix + "Gain", gainSlider_);
  qAttachment_ =
      std::make_unique<APVTS::SliderAttachment>(apvts, prefix + "Q", qSlider_);

  // Filter order Design
  for (int order = 1; order <= 8; ++order) {
    orderBox_.addItem(std::to_string(order), order);
  }
  addAndMakeVisible(orderBox_);
  orderAttachment_ = std::make_unique<APVTS::ComboBoxAttachment>(
      apvts, prefix + "Order", orderBox_);
}

void BandRowComponent::paint(juce::Graphics &g) {
  Theme::drawPanel(g, getLocalBounds().toFloat());
}

void BandRowComponent::resized() {
  namespace Metrics = Theme::Metrics;

  auto area = getLocalBounds().reduced(Metrics::rowPadding, 0);
  area = area.withSizeKeepingCentre(
      area.getWidth(), std::min(area.getHeight(), Metrics::controlHeight));
  constexpr int gap = Metrics::controlGap;

  enabledButton_.setBounds(area.removeFromLeft(Metrics::toggleWidth));
  area.removeFromLeft(gap);

  typeBox_.setBounds(area.removeFromLeft(Metrics::typeBoxWidth));
  area.removeFromLeft(gap);

  orderBox_.setBounds(area.removeFromRight(Metrics::orderBoxWidth));
  area.removeFromRight(gap);

  const int sliderWidth = (area.getWidth() - 2 * gap) / 3;
  freqSlider_.setBounds(area.removeFromLeft(sliderWidth));
  area.removeFromLeft(gap);
  gainSlider_.setBounds(area.removeFromLeft(sliderWidth));
  area.removeFromLeft((gap));
  qSlider_.setBounds(area);
}