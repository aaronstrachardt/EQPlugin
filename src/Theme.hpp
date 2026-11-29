#pragma once
#include <algorithm>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace Theme {

namespace Colours {
inline const juce::Colour gradientTop{0xff9EA8E8};
inline const juce::Colour gradientBottom{0xff1A2B9C};
inline const juce::Colour ink{0xff0A0F3D};
inline const juce::Colour light{0xffF3F5FF};

inline const juce::Colour panel = ink.withAlpha(0.55f);
inline const juce::Colour panelOutlineTop = light.withAlpha(0.20f);
inline const juce::Colour panelOutlineBottom = light.withAlpha(0.05f);

inline const juce::Colour text = light;
inline const juce::Colour textMuted = light.withAlpha(0.60f);
inline const juce::Colour textOnAccent = ink;

inline const juce::Colour accent = gradientTop;
inline const juce::Colour accentHover = gradientTop.brighter(0.35f);

inline const juce::Colour controlFill = light.withAlpha(0.07f);
inline const juce::Colour controlFillHover = light.withAlpha(0.14f);
inline const juce::Colour controlOutline = light.withAlpha(0.14f);
inline const juce::Colour controlArrow = light.withAlpha(0.70f);

inline const juce::Colour sliderFillStart = gradientTop.withAlpha(0.18f);
inline const juce::Colour sliderFillEnd = gradientTop.withAlpha(0.42f);
inline const juce::Colour sliderThumb = gradientTop;
inline const juce::Colour textEditBackground = ink;
inline const juce::Colour textEditHighlight = gradientTop.withAlpha(0.45f);

inline const juce::Colour menuBackground{0xff141B5C};
inline const juce::Colour menuOutline = light.withAlpha(0.14f);
inline const juce::Colour menuHighlight = gradientTop.withAlpha(0.28f);
inline const juce::Colour menuSeparator = light.withAlpha(0.14f);

inline const juce::Colour plotBackground = ink.withAlpha(0.38f);
inline const juce::Colour plotOutline = light.withAlpha(0.10f);
inline const juce::Colour gridLine = light.withAlpha(0.07f);
inline const juce::Colour zeroLine = light.withAlpha(0.30f);
inline const juce::Colour axisLabel = textMuted;

inline const juce::Colour spectrumFillTop = gradientTop.withAlpha(0.34f);
inline const juce::Colour spectrumFillBottom = gradientTop.withAlpha(0.03f);
inline const juce::Colour spectrumLine = gradientTop.withAlpha(0.55f);

inline const juce::Colour curveLine = light;
inline const juce::Colour curveGlow = gradientTop.withAlpha(0.22f);
inline const juce::Colour curveFill = gradientTop.withAlpha(0.14f);

inline const juce::Colour nodeFill = accent;
inline const juce::Colour nodeOutline = light;
inline const juce::Colour nodeText = textOnAccent;
inline const juce::Colour nodeHalo = gradientTop.withAlpha(0.28f);
} // namespace Colours

namespace Metrics {
inline constexpr int editorWidth = 1280;
inline constexpr int editorHeight = 720;
inline constexpr int editorPadding = 12;
inline constexpr int panelGap = 12;
inline constexpr int sidebarWidth = 460;

inline constexpr float panelRadius = 12.0f;
inline constexpr float controlRadius = 7.0f;
inline constexpr float outlineThickness = 1.0f;

inline constexpr int rowGap = 8;
inline constexpr int rowPadding = 12;
inline constexpr int controlHeight = 34;
inline constexpr int controlGap = 6;
inline constexpr int toggleWidth = 30;
inline constexpr int typeBoxWidth = 100;
inline constexpr int orderBoxWidth = 50;
inline constexpr float disabledRowAlpha = 0.40f;

inline constexpr float toggleSize = 28.0f;
inline constexpr float sliderThumbWidth = 2.0f;
inline constexpr int comboTextInset = 10;
inline constexpr int comboArrowZone = 22;
inline constexpr float comboArrowWidth = 8.0f;
inline constexpr float comboArrowHeight = 4.0f;
inline constexpr float comboArrowThickness = 1.5f;

inline constexpr int menuBorder = 4;
inline constexpr float menuItemRadius = 5.0f;
inline constexpr int menuItemInsetX = 3;
inline constexpr int menuItemInsetY = 1;
inline constexpr int menuTextInset = 9;
inline constexpr int menuTickZone = 18;
inline constexpr float menuTickSize = 6.0f;

inline constexpr float plotInsetX = 40.0f;
inline constexpr float plotInsetY = 28.0f;
inline constexpr float plotRadius = 8.0f;
inline constexpr float axisLabelGap = 6.0f;
inline constexpr float axisLabelWidth = 36.0f;
inline constexpr float axisLabelHeight = 16.0f;

inline constexpr float spectrumLineThickness = 1.0f;
inline constexpr float curveThickness = 2.0f;
inline constexpr float curveGlowThickness = 7.0f;

inline constexpr float nodeRadius = 9.0f;
inline constexpr float nodeOutlineThickness = 1.5f;
inline constexpr float nodeHaloRadius = 16.0f;
} // namespace Metrics

namespace Fonts {
inline constexpr float axisSize = 11.0f;
inline constexpr float nodeSize = 11.0f;
inline constexpr float controlSize = 13.0f;
inline constexpr float menuSize = 14.0f;

inline juce::Font regular(float size) {
  return juce::Font(juce::FontOptions(size));
}

inline juce::Font bold(float size) {
  return juce::Font(juce::FontOptions(size, juce::Font::bold));
}
} // namespace Fonts

inline void drawBackground(juce::Graphics &g, juce::Rectangle<float> bounds) {
  g.setGradientFill(juce::ColourGradient::vertical(
      Colours::gradientTop, bounds.getY(), Colours::gradientBottom,
      bounds.getBottom()));
  g.fillRect(bounds);
}

inline void drawPanel(juce::Graphics &g, juce::Rectangle<float> bounds) {
  g.setColour(Colours::panel);
  g.fillRoundedRectangle(bounds, Metrics::panelRadius);

  g.setGradientFill(juce::ColourGradient::vertical(
      Colours::panelOutlineTop, bounds.getY(), Colours::panelOutlineBottom,
      bounds.getBottom()));
  g.drawRoundedRectangle(bounds.reduced(Metrics::outlineThickness * 0.5f),
                         Metrics::panelRadius, Metrics::outlineThickness);
}

inline void drawControl(juce::Graphics &g, juce::Rectangle<float> bounds) {
  g.setColour(Colours::controlFill);
  g.fillRoundedRectangle(bounds, Metrics::controlRadius);

  g.setColour(Colours::controlOutline);
  g.drawRoundedRectangle(bounds.reduced(Metrics::outlineThickness * 0.5f),
                         Metrics::controlRadius, Metrics::outlineThickness);
}

class LookAndFeel : public juce::LookAndFeel_V4 {
public:
  LookAndFeel() {
    setColour(juce::ComboBox::textColourId, Colours::text);

    setColour(juce::Slider::textBoxTextColourId, Colours::text);
    setColour(juce::Slider::textBoxOutlineColourId,
              juce::Colours::transparentBlack);
    setColour(juce::Slider::textBoxBackgroundColourId,
              Colours::textEditBackground);
    setColour(juce::Slider::textBoxHighlightColourId,
              Colours::textEditHighlight);
    setColour(juce::TextEditor::highlightedTextColourId, Colours::text);
    setColour(juce::CaretComponent::caretColourId, Colours::text);

    setColour(juce::PopupMenu::backgroundColourId, Colours::menuBackground);
    setColour(juce::PopupMenu::textColourId, Colours::text);
    setColour(juce::PopupMenu::highlightedBackgroundColourId,
              Colours::menuHighlight);
    setColour(juce::PopupMenu::highlightedTextColourId, Colours::text);
  }

  void drawToggleButton(juce::Graphics &g, juce::ToggleButton &button,
                        bool highlighted, bool) override {
    const auto area = button.getLocalBounds().toFloat();
    const float size =
        std::min({area.getWidth(), area.getHeight(), Metrics::toggleSize});
    const auto badge = area.withSizeKeepingCentre(size, size)
                           .reduced(Metrics::outlineThickness * 0.5f);
    const bool on = button.getToggleState();

    if (on) {
      g.setColour(highlighted ? Colours::accentHover : Colours::accent);
      g.fillEllipse(badge);
    } else {
      g.setColour(highlighted ? Colours::controlFillHover
                              : Colours::controlFill);
      g.fillEllipse(badge);
      g.setColour(Colours::controlOutline);
      g.drawEllipse(badge, Metrics::outlineThickness);
    }

    g.setColour(on ? Colours::textOnAccent : Colours::textMuted);
    g.setFont(Fonts::bold(Fonts::controlSize));
    g.drawText(button.getButtonText(), badge, juce::Justification::centred,
               false);
  }

  void drawComboBox(juce::Graphics &g, int width, int height, bool, int, int,
                    int, int, juce::ComboBox &) override {
    auto bounds = juce::Rectangle<int>(width, height).toFloat();
    drawControl(g, bounds);

    const auto arrow =
        bounds.removeFromRight(static_cast<float>(Metrics::comboArrowZone))
            .withTrimmedRight(static_cast<float>(Metrics::comboTextInset) *
                              0.5f)
            .withSizeKeepingCentre(Metrics::comboArrowWidth,
                                   Metrics::comboArrowHeight);

    juce::Path chevron;
    chevron.startNewSubPath(arrow.getTopLeft());
    chevron.lineTo(arrow.getCentreX(), arrow.getBottom());
    chevron.lineTo(arrow.getTopRight());

    g.setColour(Colours::controlArrow);
    g.strokePath(chevron, juce::PathStrokeType(Metrics::comboArrowThickness,
                                               juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
  }

  juce::Font getComboBoxFont(juce::ComboBox &) override {
    return Fonts::regular(Fonts::controlSize);
  }

  void positionComboBoxText(juce::ComboBox &box, juce::Label &label) override {
    label.setBounds(Metrics::comboTextInset, 0,
                    box.getWidth() - Metrics::comboTextInset -
                        Metrics::comboArrowZone,
                    box.getHeight());
    label.setFont(getComboBoxFont(box));
  }

  void drawLinearSlider(juce::Graphics &g, int x, int y, int width, int height,
                        float sliderPos, float minSliderPos, float maxSliderPos,
                        juce::Slider::SliderStyle style,
                        juce::Slider &slider) override {
    if (style != juce::Slider::LinearBar) {
      juce::LookAndFeel_V4::drawLinearSlider(g, x, y, width, height, sliderPos,
                                             minSliderPos, maxSliderPos, style,
                                             slider);
      return;
    }

    const auto bounds = slider.getLocalBounds().toFloat();
    juce::Path shape;
    shape.addRoundedRectangle(bounds, Metrics::controlRadius);

    g.setColour(Colours::controlFill);
    g.fillPath(shape);

    const bool bipolar = slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0;
    const float anchor =
        bipolar ? slider.getPositionOfValue(0.0) : bounds.getX();

    g.saveState();
    g.reduceClipRegion(shape);

    g.setGradientFill(juce::ColourGradient::horizontal(
        Colours::sliderFillStart, bounds.getX(), Colours::sliderFillEnd,
        bounds.getRight()));
    g.fillRect(juce::Rectangle<float>::leftTopRightBottom(
        std::min(anchor, sliderPos), bounds.getY(), std::max(anchor, sliderPos),
        bounds.getBottom()));

    g.setColour(Colours::sliderThumb);
    g.fillRect(
        juce::Rectangle<float>(Metrics::sliderThumbWidth, bounds.getHeight())
            .withCentre({sliderPos, bounds.getCentreY()}));

    g.restoreState();

    g.setColour(Colours::controlOutline);
    g.drawRoundedRectangle(bounds.reduced(Metrics::outlineThickness * 0.5f),
                           Metrics::controlRadius, Metrics::outlineThickness);
  }

  juce::Label *createSliderTextBox(juce::Slider &slider) override {
    auto *label = juce::LookAndFeel_V4::createSliderTextBox(slider);
    label->setFont(Fonts::regular(Fonts::controlSize));
    return label;
  }

  void fillTextEditorBackground(juce::Graphics &g, int width, int height,
                                juce::TextEditor &editor) override {
    g.setColour(editor.findColour(juce::TextEditor::backgroundColourId));
    g.fillRoundedRectangle(juce::Rectangle<int>(width, height).toFloat(),
                           Metrics::controlRadius);
  }

  void drawTextEditorOutline(juce::Graphics &, int, int,
                             juce::TextEditor &) override {}

  juce::Font getPopupMenuFont() override {
    return Fonts::regular(Fonts::menuSize);
  }

  int getPopupMenuBorderSize() override { return Metrics::menuBorder; }

  void drawPopupMenuBackground(juce::Graphics &g, int width,
                               int height) override {
    g.fillAll(Colours::menuBackground);
    g.setColour(Colours::menuOutline);
    g.drawRect(0, 0, width, height);
  }

  void drawPopupMenuItem(juce::Graphics &g, const juce::Rectangle<int> &area,
                         bool isSeparator, bool isActive, bool isHighlighted,
                         bool isTicked, bool, const juce::String &text,
                         const juce::String &, const juce::Drawable *,
                         const juce::Colour *) override {
    if (isSeparator) {
      g.setColour(Colours::menuSeparator);
      g.fillRect(area.reduced(Metrics::menuTextInset, 0)
                     .withSizeKeepingCentre(
                         area.getWidth() - 2 * Metrics::menuTextInset, 1));
      return;
    }

    auto row = area.reduced(Metrics::menuItemInsetX, Metrics::menuItemInsetY);

    if (isHighlighted && isActive) {
      g.setColour(Colours::menuHighlight);
      g.fillRoundedRectangle(row.toFloat(), Metrics::menuItemRadius);
    }

    row.removeFromLeft(Metrics::menuTextInset);
    const auto tickZone = row.removeFromRight(Metrics::menuTickZone).toFloat();

    if (isTicked) {
      g.setColour(Colours::accent);
      g.fillEllipse(tickZone.withSizeKeepingCentre(Metrics::menuTickSize,
                                                   Metrics::menuTickSize));
    }

    g.setColour(isActive ? Colours::text : Colours::textMuted);
    g.setFont(getPopupMenuFont());
    g.drawFittedText(text, row, juce::Justification::centredLeft, 1);
  }
};

} // namespace Theme
