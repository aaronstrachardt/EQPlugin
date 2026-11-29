#include "EQPlotComponent.hpp"
#include "PluginProcessor.hpp"
#include "Theme.hpp"
#include "dsp/filter/FilterDesign.hpp"
#include "dsp/util/FrequencyResponse.hpp"
#include "juce_audio_processors/juce_audio_processors.h"
#include "juce_core/juce_core.h"
#include "juce_graphics/juce_graphics.h"
#include <algorithm>
#include <array>
#include <cstddef>
#include <string>

EQPlotComponent::EQPlotComponent(juce::AudioProcessorValueTreeState &apvts,
                                 EQPluginAudioProcessor &processor,
                                 double sampleRate)
    : processor_(processor), apvts_(apvts), sampleRate_(sampleRate) {
  startTimerHz(30);
}

void EQPlotComponent::timerCallback() {
  sections_.clear();
  const double nyquist = sampleRate_ * 0.49;

  for (int i = 0; i < kBands; ++i) {
    const auto id = "band" + std::to_string(i);
    const auto load = [this, &id](const char *suffix) {
      const auto *value = apvts_.getRawParameterValue(id + suffix);
      return value != nullptr ? value->load(std::memory_order_relaxed) : 0.0f;
    };

    const float freq = load("Freq");
    const float gain = load("Gain");
    const float q = load("Q");
    const int type = static_cast<int>(load("Type") + 0.5f);
    const bool enabled = load("Enabled") >= 0.5f;

    nodes_[static_cast<size_t>(i)] = {enabled, type, freq, gain, q};

    if (load("Enabled") < 0.5f) {
      continue;
    }

    const filter::DesignedBand designed = filter::designBand(
        static_cast<filter::FilterType>(static_cast<int>(load("Type") + 0.5f)),
        static_cast<int>(load("Order") + 0.5f), sampleRate_,
        std::min(static_cast<double>(load("Freq")), nyquist), load("Q"),
        load("Gain"));

    for (int stage = 0; stage < designed.stage_count; ++stage) {
      sections_.push_back(designed.stages[static_cast<size_t>(stage)]);
    }
  }
  if (processor_.pullAndProcessSpectrum(fftScratchWindow_)) {
    rebuildSpectrum(getPlotArea());
  }

  repaint();
}

juce::Rectangle<float> EQPlotComponent::getPlotArea() const {
  return getLocalBounds().toFloat().reduced(Theme::Metrics::plotInsetX,
                                            Theme::Metrics::plotInsetY);
}

bool EQPlotComponent::bandUsesGain(int type) const {
  return type == 4 || type == 5 || type == 6;
}

juce::Point<float>
EQPlotComponent::getNodePosition(int bandIndex,
                                 juce::Rectangle<float> area) const {
  const auto &node = nodes_[static_cast<size_t>(bandIndex)];
  const float x = freqToX(node.freq, area);
  const float y =
      bandUsesGain(node.type) ? dbToY(node.gain, area) : dbToY(0.0f, area);

  return {x, y};
}

float EQPlotComponent::freqToX(float freq, juce::Rectangle<float> area) const {
  const float norm = juce::mapFromLog10(freq, minFreq_, maxFreq_);
  return area.getX() + norm * area.getWidth();
}

float EQPlotComponent::dbToY(float db, juce::Rectangle<float> area) const {
  return juce::jmap(db, minDb_, maxDb_, area.getBottom(), area.getY());
}

void EQPlotComponent::paint(juce::Graphics &g) {
  namespace Colours = Theme::Colours;
  namespace Metrics = Theme::Metrics;

  Theme::drawPanel(g, getLocalBounds().toFloat());

  const auto plotArea = getPlotArea();
  juce::Path plotShape;
  plotShape.addRoundedRectangle(plotArea, Metrics::plotRadius);

  g.setColour(Colours::plotBackground);
  g.fillPath(plotShape);

  constexpr std::array<float, 10> freqs{30.0f,    50.0f,   100.0f,  200.0f,
                                        500.0f,   1000.0f, 2000.0f, 5000.0f,
                                        10000.0f, 20000.0f};
  constexpr std::array<const char *, 10> freqLabels{
      "30", "50", "100", "200", "500", "1k", "2k", "5k", "10k", "20k"};
  constexpr std::array<float, 9> dbLevels{-24.0f, -18.0f, -12.0f, -6.0f, 0.0f,
                                          6.0f,   12.0f,  18.0f,  24.0f};

  g.saveState();
  g.reduceClipRegion(plotShape);

  g.setColour(Colours::gridLine);
  for (float freq : freqs) {
    g.drawVerticalLine(static_cast<int>(freqToX(freq, plotArea)),
                       plotArea.getY(), plotArea.getBottom());
  }

  for (float db : dbLevels) {
    g.setColour(db == 0.0f ? Colours::zeroLine : Colours::gridLine);
    g.drawHorizontalLine(static_cast<int>(dbToY(db, plotArea)),
                         plotArea.getX(), plotArea.getRight());
  }

  if (!spectrumPath_.isEmpty()) {
    g.setGradientFill(juce::ColourGradient::vertical(
        Colours::spectrumFillTop, plotArea.getY(), Colours::spectrumFillBottom,
        plotArea.getBottom()));
    g.fillPath(spectrumPath_);

    g.setColour(Colours::spectrumLine);
    g.strokePath(spectrumPath_,
                 juce::PathStrokeType(Metrics::spectrumLineThickness));
  }

  rebuildCurve(plotArea);

  if (!curvePath_.isEmpty()) {
    const float zeroY = dbToY(0.0f, plotArea);
    juce::Path curveFill(curvePath_);
    curveFill.lineTo(plotArea.getRight(), zeroY);
    curveFill.lineTo(plotArea.getX(), zeroY);
    curveFill.closeSubPath();

    g.setColour(Colours::curveFill);
    g.fillPath(curveFill);
  }

  g.setColour(Colours::curveGlow);
  g.strokePath(curvePath_, juce::PathStrokeType(Metrics::curveGlowThickness,
                                                juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));

  g.setColour(Colours::curveLine);
  g.strokePath(curvePath_, juce::PathStrokeType(Metrics::curveThickness,
                                                juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));

  g.restoreState();

  g.setColour(Colours::plotOutline);
  g.drawRoundedRectangle(plotArea, Metrics::plotRadius,
                         Metrics::outlineThickness);

  g.setColour(Colours::axisLabel);
  g.setFont(Theme::Fonts::regular(Theme::Fonts::axisSize));

  for (size_t i = 0; i < freqs.size(); ++i) {
    g.drawText(freqLabels[i],
               juce::Rectangle<float>(Metrics::axisLabelWidth,
                                      Metrics::axisLabelHeight)
                   .withCentre({freqToX(freqs[i], plotArea),
                                plotArea.getBottom() + Metrics::axisLabelGap +
                                    Metrics::axisLabelHeight * 0.5f}),
               juce::Justification::centred, false);
  }

  for (float db : dbLevels) {
    const float y = dbToY(db, plotArea);
    const juce::String label =
        (db > 0.0f ? "+" : "") + juce::String(static_cast<int>(db));
    g.drawText(label,
               juce::Rectangle<float>::leftTopRightBottom(
                   0.0f, y - Metrics::axisLabelHeight * 0.5f,
                   plotArea.getX() - Metrics::axisLabelGap,
                   y + Metrics::axisLabelHeight * 0.5f),
               juce::Justification::centredRight, false);
  }

  g.setFont(Theme::Fonts::bold(Theme::Fonts::nodeSize));

  for (int i = 0; i < kBands; ++i) {
    const auto &node = nodes_[static_cast<size_t>(i)];
    if (!node.enabled) {
      continue;
    }

    const auto pos = getNodePosition(i, plotArea);
    const auto circle = juce::Rectangle<float>(Metrics::nodeRadius * 2.0f,
                                               Metrics::nodeRadius * 2.0f)
                            .withCentre(pos);

    if (i == draggedBand_) {
      g.setColour(Colours::nodeHalo);
      g.fillEllipse(juce::Rectangle<float>(Metrics::nodeHaloRadius * 2.0f,
                                           Metrics::nodeHaloRadius * 2.0f)
                        .withCentre(pos));
    }

    g.setColour(Colours::nodeFill);
    g.fillEllipse(circle);

    g.setColour(Colours::nodeOutline);
    g.drawEllipse(circle, Metrics::nodeOutlineThickness);

    g.setColour(Colours::nodeText);
    g.drawText(juce::String(i + 1), circle, juce::Justification::centred,
               false);
  }
}

void EQPlotComponent::rebuildSpectrum(juce::Rectangle<float> area) {
  spectrumPath_.clear();
  if (area.isEmpty() || sampleRate_ <= 0.0) {
    return;
  }

  const auto mags = processor_.getSpectrumMagnitudesDb();
  const float binWidth = static_cast<float>(sampleRate_) /
                         static_cast<float>(EQPluginAudioProcessor::kFftSize);

  // dB-Bereich für das Spektrum (z. B. -90 dBFS unten bis 0 dBFS oben)
  auto specDbToY = [&area](float db) {
    return juce::jmap(juce::jlimit(-90.0f, 0.0f, db), -90.0f, 0.0f,
                      area.getBottom(), area.getY());
  };

  bool started = false;
  for (std::size_t k = 1; k < mags.size(); ++k) {
    const float freq = static_cast<float>(k) * binWidth;
    if (freq < minFreq_) {
      continue;
    }
    if (freq > maxFreq_) {
      break;
    }

    const float x = freqToX(freq, area);
    const float y = specDbToY(mags[k]);

    if (!started) {
      spectrumPath_.startNewSubPath(area.getX(), area.getBottom());
      spectrumPath_.lineTo(area.getX(), y);
      spectrumPath_.lineTo(x, y);
      started = true;
    } else {
      spectrumPath_.lineTo(x, y);
    }
  }

  if (started) {
    spectrumPath_.lineTo(area.getRight(), area.getBottom());
    spectrumPath_.closeSubPath();
  }
}

void EQPlotComponent::rebuildCurve(juce::Rectangle<float> area) {
  curvePath_.clear();
  if (area.isEmpty()) {
    return;
  }

  for (int i = 0; i <= kCurveSteps; ++i) {
    const float norm = static_cast<float>(i) / static_cast<float>(kCurveSteps);
    const float freq = juce::mapToLog10(norm, minFreq_, maxFreq_);
    const float x = freqToX(freq, area);
    const float y = dbToY(static_cast<float>(dsp::cascadeMagnitudeDb(
                              sections_, freq, sampleRate_)),
                          area);

    if (i == 0) {
      curvePath_.startNewSubPath(x, y);
    } else {
      curvePath_.lineTo(x, y);
    }
  }
}

// MOuse interactions

void EQPlotComponent::showFilterTypeMenu(int bandIndex) {
  const juce::StringArray filterTypes{"Lowpass",   "Highpass", "Bandpass",
                                      "Notch",     "Peaking",  "LowShelf",
                                      "HighShelf", "Allpass"};

  juce::PopupMenu menu;
  menu.setLookAndFeel(&getLookAndFeel());
  const int currentType = nodes_[static_cast<size_t>(bandIndex)].type;

  for (int t = 0; t < filterTypes.size(); ++t) {
    menu.addItem(t + 1, filterTypes[t], true, t == currentType);
  }

  menu.addSeparator();
  menu.addItem(100, "Bypass / Off");

  menu.showMenuAsync(
      juce::PopupMenu::Options().withTargetComponent(this).withMousePosition(),
      [this, bandIndex](int chosenId) {
        if (chosenId == 0) {
          return;
        }

        const auto prefix = "band" + std::to_string(bandIndex);
        if (chosenId == 100) {
          if (auto *enParam = apvts_.getParameter(prefix + "Enabled")) {
            enParam->beginChangeGesture();
            enParam->setValueNotifyingHost(0.0f);
            enParam->endChangeGesture();
          }
          return;
        }

        if (auto *typeParam = apvts_.getParameter(prefix + "Type")) {
          const int newTypeIndex = chosenId - 1;
          typeParam->beginChangeGesture();
          typeParam->setValueNotifyingHost(
              typeParam->convertTo0to1(static_cast<float>(newTypeIndex)));
          typeParam->endChangeGesture();
        }
      });
}

void EQPlotComponent::mouseDown(const juce::MouseEvent &e) {
  const auto area = getPlotArea();
  draggedBand_ = -1;

  for (int i = 0; i < kBands; ++i) {
    if (!nodes_[static_cast<size_t>(i)].enabled) {
      continue;
    }

    if (e.position.getDistanceFrom(getNodePosition(i, area)) <= 12.0f) {
      if (e.mods.isPopupMenu()) {
        showFilterTypeMenu(i);
        return;
      }

      draggedBand_ = i;
      const auto prefix = "band" + std::to_string(i);
      if (auto *p = apvts_.getParameter(prefix + "Freq"))
        p->beginChangeGesture();
      if (bandUsesGain(nodes_[static_cast<size_t>(i)].type)) {
        if (auto *p = apvts_.getParameter(prefix + "Gain"))
          p->beginChangeGesture();
      }
      return;
    }
  }

  if (!e.mods.isPopupMenu() && area.contains(e.position)) {
    const float normX = juce::jlimit(
        0.0f, 1.0f, (e.position.x - area.getX()) / area.getWidth());
    const float clickFreq = juce::mapToLog10(normX, minFreq_, maxFreq_);
    const float curveDb = static_cast<float>(
        dsp::cascadeMagnitudeDb(sections_, clickFreq, sampleRate_));
    const float curveY = dbToY(curveDb, area);

    if (std::abs(e.position.y - curveY) <= 12.0f) {
      for (int i = 0; i < kBands; ++i) {
        if (!nodes_[static_cast<size_t>(i)].enabled) {
          const auto prefix = "band" + std::to_string(i);

          if (auto *enParam = apvts_.getParameter(prefix + "Enabled")) {
            enParam->beginChangeGesture();
            enParam->setValueNotifyingHost(1.0f);
            enParam->endChangeGesture();
          }

          if (auto *freqParam = apvts_.getParameter(prefix + "Freq")) {
            freqParam->beginChangeGesture();
            freqParam->setValueNotifyingHost(
                freqParam->convertTo0to1(clickFreq));
          }

          const float clickGain = juce::jmap(e.position.y, area.getBottom(),
                                             area.getY(), minDb_, maxDb_);
          if (bandUsesGain(nodes_[static_cast<size_t>(i)].type)) {
            if (auto *gainParam = apvts_.getParameter(prefix + "Gain")) {
              gainParam->beginChangeGesture();
              gainParam->setValueNotifyingHost(
                  gainParam->convertTo0to1(clickGain));
            }
          }

          nodes_[static_cast<size_t>(i)].enabled = true;
          nodes_[static_cast<size_t>(i)].freq = clickFreq;
          nodes_[static_cast<size_t>(i)].gain = clickGain;
          draggedBand_ = i;
          repaint();
          return;
        }
      }
    }
  }
}

void EQPlotComponent::mouseDrag(const juce::MouseEvent &e) {
  if (draggedBand_ < 0) {
    return;
  }

  const auto area = getPlotArea();
  const float normX =
      juce::jlimit(0.0f, 1.0f, (e.position.x - area.getX()) / area.getWidth());
  const float newFreq = juce::mapToLog10(normX, minFreq_, maxFreq_);

  const auto prefix = "band" + std::to_string(draggedBand_);
  if (auto *freqParam = apvts_.getParameter(prefix + "Freq")) {
    freqParam->setValueNotifyingHost(freqParam->convertTo0to1(newFreq));
  }

  if (bandUsesGain(nodes_[static_cast<size_t>(draggedBand_)].type)) {
    const float clampedY =
        juce::jlimit(area.getY(), area.getBottom(), e.position.y);
    const float newGain =
        juce::jmap(clampedY, area.getBottom(), area.getY(), minDb_, maxDb_);

    if (auto *gainParam = apvts_.getParameter(prefix + "Gain")) {
      gainParam->setValueNotifyingHost(gainParam->convertTo0to1(newGain));
    }
  }
}

void EQPlotComponent::mouseUp(const juce::MouseEvent &) {
  if (draggedBand_ >= 0) {
    const auto prefix = "band" + std::to_string(draggedBand_);
    if (auto *p = apvts_.getParameter(prefix + "Freq"))
      p->endChangeGesture();
    if (bandUsesGain(nodes_[static_cast<size_t>(draggedBand_)].type)) {
      if (auto *p = apvts_.getParameter(prefix + "Gain"))
        p->endChangeGesture();
    }
    draggedBand_ = -1;
  }
}

void EQPlotComponent::mouseWheelMove(const juce::MouseEvent &e,
                                     const juce::MouseWheelDetails &wheel) {
  const auto area = getPlotArea();
  int targetBand = draggedBand_;

  if (targetBand < 0) {
    for (int i = 0; i < kBands; ++i) {
      if (nodes_[static_cast<size_t>(i)].enabled &&
          e.position.getDistanceFrom(getNodePosition(i, area)) <= 14.0f) {
        targetBand = i;
        break;
      }
    }
  }

  if (targetBand >= 0) {
    const auto prefix = "band" + std::to_string(targetBand);
    if (auto *qParam = apvts_.getParameter(prefix + "Q")) {
      const float currentNorm = qParam->getValue();
      const float nextNorm =
          juce::jlimit(0.0f, 1.0f, currentNorm + wheel.deltaY * 0.15f);
      qParam->beginChangeGesture();
      qParam->setValueNotifyingHost(nextNorm);
      qParam->endChangeGesture();
    }
  }
}