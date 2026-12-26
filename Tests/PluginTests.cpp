#include "Parameters.h"
#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <catch2/catch_test_macros.hpp>

namespace {

juce::TextButton* findSettingsButton(juce::Component& root)
{
    if (root.getNumChildComponents() > 0)
        if (auto* btn = dynamic_cast<juce::TextButton*>(root.getChildComponent(0)))
            return btn;
    if (root.getNumChildComponents() > 1)
        if (auto* btn = dynamic_cast<juce::TextButton*>(root.getChildComponent(1)))
            return btn;
    return nullptr;
}

void verifyScaleLayout(VisualizerProcessor& processor, int scale, const char* expectedButtonText)
{
    processor.editorScale = scale;
    std::unique_ptr<juce::AudioProcessorEditor> baseEditor(processor.createEditor());
    auto* editor = dynamic_cast<VisualizerEditor*>(baseEditor.get());
    REQUIRE(editor != nullptr);
    CHECK(editor->getWidth() == wcv::kVisWidth * scale);
    CHECK(editor->getHeight() == wcv::kVisHeight * scale + 24);
    CHECK(editor->getTooltip().isNotEmpty());

    auto* settingsBtn = findSettingsButton(*editor);
    REQUIRE(settingsBtn != nullptr);
    CHECK(settingsBtn->getWidth() >= wcv::kVisWidth);
    CHECK(settingsBtn->getButtonText() == expectedButtonText);
    CHECK(settingsBtn->getTooltip().isNotEmpty());
}

} // namespace

TEST_CASE("VisualizerEditor scales 1x..10x with readable bottom bar and guards bottom-bar mode clicks")
{
    juce::ScopedJuceInitialiser_GUI gui;
    VisualizerProcessor processor;

    verifyScaleLayout(processor, 1, "Options");
    verifyScaleLayout(processor, 2, "Options");
    verifyScaleLayout(processor, 3, "Options & Themes");
    verifyScaleLayout(processor, 4, "Visualizer Options & Themes");
    verifyScaleLayout(processor, 10, "Visualizer Options & Themes");

    processor.editorScale = 3;
    std::unique_ptr<juce::AudioProcessorEditor> baseEditor(processor.createEditor());
    auto* editor = dynamic_cast<VisualizerEditor*>(baseEditor.get());
    REQUIRE(editor != nullptr);

    const auto source = juce::Desktop::getInstance().getMainMouseSource();
    const auto now = juce::Time::getCurrentTime();
    const auto makeMouse = [&](juce::Point<float> pt, juce::ModifierKeys mods) {
        return juce::MouseEvent(source, pt, mods,
                                1.0f, 0.0f, 0.0f, 0.0f, 0.0f, editor, editor, now, pt, now, 1, false);
    };

    const auto initialMode = params::readSettings(processor.parameters).mode;
    editor->mouseDown(makeMouse({ 20.0f, 10.0f }, juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier)));
    const auto afterCanvasClick = params::readSettings(processor.parameters).mode;
    CHECK(afterCanvasClick != initialMode);

    // Clicking in the bottom 24px bar must not cycle visualizer mode.
    const float bottomY = static_cast<float>(wcv::kVisHeight * 3 + 12);
    editor->mouseDown(makeMouse({ 20.0f, bottomY }, juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier)));
    CHECK(params::readSettings(processor.parameters).mode == afterCanvasClick);
}
