#include "YCLUIDescription.h"
#include "ui/Knob.h"
#include "ui/MeterView.h"
#include "ui/PresetManager.h"
#include "YCLParameters.h"
#include <vstgui/lib/cbitmap.h>
#include <vstgui/lib/cframe.h>
#include <vstgui/lib/cstring.h>

using namespace VSTGUI;

namespace YCL {
namespace UI {

// ---- Static Color Definitions ----
const CColor YCLUIDescription::kColorBackground(0x1A, 0x1A, 0x1A, 0xFF);       // #1A1A1A
const CColor YCLUIDescription::kColorPanel(0x24, 0x24, 0x24, 0xFF);            // #242424
const CColor YCLUIDescription::kColorPanelHighlight(0x2E, 0x2E, 0x2E, 0xFF);   // #2E2E2E
const CColor YCLUIDescription::kColorPink(0xFF, 0x2D, 0x9E, 0xFF);             // #FF2D9E
const CColor YCLUIDescription::kColorPinkBright(0xFF, 0x6B, 0xC5, 0xFF);       // #FF6BC5
const CColor YCLUIDescription::kColorPinkDark(0xCC, 0x00, 0x7A, 0xFF);         // #CC007A
const CColor YCLUIDescription::kColorText(0xFF, 0xFF, 0xFF, 0xFF);             // #FFFFFF
const CColor YCLUIDescription::kColorTextDim(0x88, 0x88, 0x88, 0xFF);          // #888888
const CColor YCLUIDescription::kColorMeterGreen(0x00, 0xFF, 0x88, 0xFF);       // #00FF88
const CColor YCLUIDescription::kColorMeterYellow(0xFF, 0xDD, 0x00, 0xFF);      // #FFDD00
const CColor YCLUIDescription::kColorMeterRed(0xFF, 0x33, 0x44, 0xFF);         // #FF3344
const CColor YCLUIDescription::kColorBorder(0x33, 0x33, 0x33, 0xFF);           // #333333

// ---- Constructor ----
YCLUIDescription::YCLUIDescription() {
    // Load custom bitmaps if needed
}

YCLUIDescription::~YCLUIDescription() = default;

// ---- createView ----
CView* YCLUIDescription::createView(const UIAttributes& attributes, IUIDescription* description) {
    const char* customViewName = attributes.getAttributeValue(IUIDescription::kCustomViewName);
    if (!customViewName) return nullptr;

    if (strcmp(customViewName, "YCLKnob") == 0) {
        return createKnob(attributes);
    } else if (strcmp(customViewName, "YCLMeter") == 0) {
        return createMeter(attributes);
    } else if (strcmp(customViewName, "YCLSpectrum") == 0) {
        return createSpectrum(attributes);
    } else if (strcmp(customViewName, "YCLPresetBrowser") == 0) {
        return createPresetBrowser(attributes);
    }

    return nullptr;
}

// ---- createController ----
CController* YCLUIDescription::createController(const UIAttributes& attributes, IUIDescription* description) {
    const char* controllerName = attributes.getAttributeValue(IUIDescription::kControllerName);
    if (!controllerName) return nullptr;

    if (strcmp(controllerName, "YCLMainController") == 0) {
        // Return main controller that handles preset loading, etc.
        return nullptr; // Handled by delegation controller
    }

    return nullptr;
}

// ---- verifyView (IUIDescription) ----
CView* YCLUIDescription::verifyView(CView* view, const UIAttributes& attributes, IUIDescription* description) {
    // Apply theme colors to standard views
    if (CControl* control = dynamic_cast<CControl*>(view)) {
        control->setBackgroundColor(kColorPanel);
        control->setFrameColor(kColorBorder);
        control->setFontColor(kColorText);
    }
    return view;
}

// ---- verifyView (IController) ----
CView* YCLUIDescription::verifyView(CView* view, const UIAttributes& attributes, IUIDescription* description, IController* controller) {
    return verifyView(view, attributes, description);
}

// ---- getControlListener ----
CControlListener* YCLUIDescription::getControlListener(const char* controlTagName) {
    // Return this as control listener for parameter binding
    return this;
}

// ---- VST3EditorDelegate ----
bool YCLUIDescription::open(VST3Editor* editor, CFrame* frame) {
    if (!frame) return false;

    // Set frame background
    frame->setBackgroundColor(kColorBackground);

    // Register custom views
    editor->registerCustomView("YCLKnob", this);
    editor->registerCustomView("YCLMeter", this);
    editor->registerCustomView("YCLSpectrum", this);
    editor->registerCustomView("YCLPresetBrowser", this);

    return true;
}

void YCLUIDescription::close(VST3Editor* editor) {
    // Cleanup if needed
}

// ---- Custom View Creators ----
CView* YCLUIDescription::createKnob(const UIAttributes& attributes) {
    // Extract parameter tag
    int32 tag = -1;
    attributes.getIntegerAttribute("tag", tag);
    if (tag < 0) return nullptr;

    // Create custom knob
    CRect size(0, 0, 64, 64); // Default size
    attributes.getRectAttribute("size", size);

    auto* knob = new Knob(size, this, tag);
    knob->setColor(Knob::ColorRole::Track, kColorPanelHighlight);
    knob->setColor(Knob::ColorRole::Indicator, kColorPink);
    knob->setColor(Knob::ColorRole::ValueText, kColorText);
    knob->setColor(Knob::ColorRole::LabelText, kColorTextDim);

    // Read attributes
    UTF8String label;
    if (attributes.getStringAttribute("label", label)) {
        knob->setLabel(label);
    }

    double minVal = 0, maxVal = 1;
    attributes.getDoubleAttribute("min", minVal);
    attributes.getDoubleAttribute("max", maxVal);
    knob->setRange(minVal, maxVal);

    return knob;
}

CView* YCLUIDescription::createMeter(const UIAttributes& attributes) {
    int32 tag = -1;
    attributes.getIntegerAttribute("tag", tag);

    CRect size(0, 0, 30, 200);
    attributes.getRectAttribute("size", size);

    bool isHorizontal = false;
    attributes.getBooleanAttribute("horizontal", isHorizontal);

    auto* meter = new MeterView(size, this, tag, isHorizontal);
    meter->setColors(kColorMeterGreen, kColorMeterYellow, kColorMeterRed, kColorPanel);
    return meter;
}

CView* YCLUIDescription::createSpectrum(const UIAttributes& attributes) {
    int32 tag = -1;
    attributes.getIntegerAttribute("tag", tag);

    CRect size(0, 0, 400, 150);
    attributes.getRectAttribute("size", size);

    auto* spectrum = new SpectrumView(size, this, tag);
    spectrum->setColors(kColorPink, kColorPinkBright, kColorPanel);
    return spectrum;
}

CView* YCLUIDescription::createPresetBrowser(const UIAttributes& attributes) {
    int32 tag = -1;
    attributes.getIntegerAttribute("tag", tag);

    CRect size(0, 0, 200, 300);
    attributes.getRectAttribute("size", size);

    auto* browser = new PresetBrowserView(size, this, tag);
    browser->setColors(kColorPanel, kColorPink, kColorText, kColorTextDim);
    return browser;
}

} // namespace UI
} // namespace YCL