#include "PluginEditor.h"

#include "Parameters.h"

#include <ranges>

namespace {

constexpr int kModeCount = 3;

// sa_get in Src/Winamp/SA.cpp drops a frame more than 400 ms from now.
constexpr std::uint32_t kStaleMs = 400;

constexpr int kButtonHeight = 24;

template <typename Frame>
void takeLatest(FrameQueue<Frame>& queue, Frame& current, std::uint32_t& lastMs, std::uint32_t now)
{
    if (const auto frame = queue.popLatest()) {
        current = *frame;
        lastMs = now;
    }
    if (now - lastMs > kStaleMs)
        current.fill(0);
}

} // namespace

VisualizerEditor::VisualizerEditor(VisualizerProcessor& owner)
    : AudioProcessorEditor(owner)
    , processor_(owner)
{
    processor_.editorOpened();
    setTooltip("Classic 76x16 spectrum and oscilloscope visualizer. Click to cycle mode (Spectrum, Oscilloscope, Off); right-click for options, viscolor.txt themes, and 1x-10x pixel scale.");
    settingsButton_.setButtonText("Visualizer Options & Themes");
    settingsButton_.setTitle("Visualizer Options and Themes");
    settingsButton_.setTooltip("Open visualizer mode, analyzer and oscilloscope options, viscolor.txt palette loader, and 1x-10x scale menu.");
    settingsButton_.onClick = [this] { showOptionsMenu(&settingsButton_); };
    addAndMakeVisible(settingsButton_);

    versionLabel_.setText("v" JucePlugin_VersionString, juce::dontSendNotification);
    versionLabel_.setJustificationType(juce::Justification::centred);
    versionLabel_.setColour(juce::Label::textColourId, juce::Colours::lightgrey);
    versionLabel_.setFont(juce::FontOptions(11.0f));
    versionLabel_.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(versionLabel_);
    setScale(owner.editorScale);
    renderImage();
    startTimerHz(wcv::kTickHz);
}

VisualizerEditor::~VisualizerEditor()
{
    stopTimer();
    processor_.editorClosed();
}

void VisualizerEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);
    g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);
    g.drawImage(image_, getLocalBounds().withTrimmedBottom(kButtonHeight).toFloat());
}

void VisualizerEditor::resized()
{
    auto bottomBar = getLocalBounds().removeFromBottom(kButtonHeight);
    const bool showVersion = bottomBar.getWidth() >= 120;
    versionLabel_.setVisible(showVersion);
    versionLabel_.setBounds(showVersion ? bottomBar.removeFromRight(bottomBar.getWidth() < 200 ? 48 : 60)
                                        : juce::Rectangle<int> {});
    settingsButton_.setBounds(bottomBar);
    settingsButton_.setButtonText(bottomBar.getWidth() < 140 ? "Options"
                                : bottomBar.getWidth() < 210 ? "Options & Themes"
                                                             : "Visualizer Options & Themes");
}

void VisualizerEditor::mouseDown(const juce::MouseEvent& event)
{
    if (event.mods.isPopupMenu() || event.mods.isAltDown()) {
        showOptionsMenu();
        return;
    }
    const int canvasHeight = wcv::kVisHeight * std::max(1, processor_.editorScale.load());
    if (event.position.y >= static_cast<float>(canvasHeight))
        return;
    const int current = static_cast<int>(params::readSettings(processor_.parameters).mode);
    setParameterIndex(params::kMode, (current + 1) % kModeCount);
}

void VisualizerEditor::timerCallback()
{
    const auto now = juce::Time::getMillisecondCounter();
    takeLatest(processor_.spectrumFrames, spectrum_, lastSpectrumMs_, now);
    takeLatest(processor_.scopeFrames, scope_, lastScopeMs_, now);
    if (!vis_.tick(params::readSettings(processor_.parameters), spectrum_, scope_))
        return;

    renderImage();
    repaint();
}

void VisualizerEditor::renderImage()
{
    const auto palette = processor_.palette();
    const juce::Image::BitmapData pixels(image_, juce::Image::BitmapData::writeOnly);
    std::ranges::for_each(std::views::iota(0, wcv::kVisHeight), [&](int y) {
        std::ranges::for_each(std::views::iota(0, wcv::kVisWidth), [&](int x) {
            const auto& rgb = palette[vis_.pixelAt(x, y)];
            pixels.setPixelColour(x, y, juce::Colour(rgb[0], rgb[1], rgb[2]));
        });
    });
}

// Mirrors the vis section of Winamp's main-window right-click menu.
void VisualizerEditor::showOptionsMenu(juce::Component* targetButton)
{
    const auto settings = params::readSettings(processor_.parameters);
    const juce::Component::SafePointer<VisualizerEditor> safe(this);
    juce::PopupMenu menu;
    addChoiceMenu(menu, params::kMode, "Modes");

    juce::PopupMenu analyzer;
    addChoiceMenu(analyzer, params::kColoring, "Coloring");
    analyzer.addItem("Show peaks", true, settings.peaks,
                     [safe, peaks = settings.peaks] {
                         if (safe != nullptr)
                             safe->setParameterIndex(params::kPeaks, peaks ? 0 : 1);
                     });
    addChoiceMenu(analyzer, params::kBandWidth, "Band width");
    menu.addSubMenu("Analyzer options", analyzer);

    addChoiceMenu(menu, params::kScopeStyle, "Oscilloscope options");
    addChoiceMenu(menu, params::kRefresh, "Refresh rate");
    addChoiceMenu(menu, params::kFalloff, "Analyzer falloff");
    addChoiceMenu(menu, params::kPeakFalloff, "Peaks falloff");

    juce::PopupMenu colors;
    colors.addItem("Load viscolor.txt...", [safe] {
        if (safe != nullptr)
            safe->chooseViscolor();
    });
    colors.addItem("Default colors", [safe] {
        if (safe == nullptr)
            return;
        safe->processor_.setViscolor({});
        safe->renderImage();
        safe->repaint();
    });
    menu.addSubMenu("Colors", colors);

    juce::PopupMenu size;
    std::ranges::for_each(std::views::iota(VisualizerProcessor::kMinScale, VisualizerProcessor::kMaxScale + 1), [&](int scale) {
        size.addItem(juce::String(scale) + "x", true, processor_.editorScale == scale, [safe, scale] {
            if (safe != nullptr)
                safe->setScale(scale);
        });
    });
    menu.addSubMenu("Size", size);

    const auto options = targetButton != nullptr
        ? juce::PopupMenu::Options().withTargetComponent(targetButton)
        : juce::PopupMenu::Options().withTargetComponent(this).withMousePosition();
    menu.showMenuAsync(options);
}

void VisualizerEditor::addChoiceMenu(juce::PopupMenu& menu, const char* parameterId, const juce::String& title)
{
    const auto* parameter = dynamic_cast<juce::AudioParameterChoice*>(processor_.parameters.getParameter(parameterId));
    const juce::Component::SafePointer<VisualizerEditor> safe(this);
    juce::PopupMenu submenu;
    std::ranges::for_each(std::views::iota(0, parameter->choices.size()), [&](int index) {
        submenu.addItem(parameter->choices[index], true, parameter->getIndex() == index,
                        [safe, parameterId, index] {
                            if (safe != nullptr)
                                safe->setParameterIndex(parameterId, index);
                        });
    });
    menu.addSubMenu(title, submenu);
}

void VisualizerEditor::setParameterIndex(const char* parameterId, int index)
{
    auto* parameter = processor_.parameters.getParameter(parameterId);
    parameter->beginChangeGesture();
    parameter->setValueNotifyingHost(parameter->convertTo0to1(static_cast<float>(index)));
    parameter->endChangeGesture();
}

void VisualizerEditor::chooseViscolor()
{
    chooser_ = std::make_unique<juce::FileChooser>("Load viscolor.txt", juce::File {}, "*.txt");
    chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [safe = juce::Component::SafePointer<VisualizerEditor>(this)](const juce::FileChooser& chooser) {
                              if (safe == nullptr)
                                  return;
                              const auto file = chooser.getResult();
                              if (file == juce::File {})
                                  return;
                              safe->processor_.setViscolor(file.loadFileAsString());
                              safe->renderImage();
                              safe->repaint();
                          });
}

void VisualizerEditor::setScale(int scale)
{
    const int clamped = std::clamp(scale, VisualizerProcessor::kMinScale, VisualizerProcessor::kMaxScale);
    processor_.editorScale = clamped;
    setSize(wcv::kVisWidth * clamped, wcv::kVisHeight * clamped + kButtonHeight);
}
