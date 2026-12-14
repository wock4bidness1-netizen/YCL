#pragma once
#include "vstgui/lib/cframe.h"
#include "vstgui/lib/cstring.h"
#include "vstgui/uidescription/uidescription.h"
#include "vstgui/uidescription/iuidescription.h"
#include "vstgui/uidescription/delegationcontroller.h"

namespace YCL {
namespace UI {

class YCLUIDescription : public VSTGUI::UIDescription,
                         public VSTGUI::IController,
                         public VSTGUI::VST3EditorDelegate {
public:
    YCLUIDescription();
    ~YCLUIDescription() override;

    // IUIDescription
    VSTGUI::CView* createView(const VSTGUI::UIAttributes& attributes, VSTGUI::IUIDescription* description) override;
    VSTGUI::CController* createController(const VSTGUI::UIAttributes& attributes, VSTGUI::IUIDescription* description) override;
    VSTGUI::CView* verifyView(VSTGUI::CView* view, const VSTGUI::UIAttributes& attributes, VSTGUI::IUIDescription* description) override;

    // IController
    VSTGUI::CView* verifyView(VSTGUI::CView* view, const VSTGUI::UIAttributes& attributes, VSTGUI::IUIDescription* description, VSTGUI::IController* controller) override;
    VSTGUI::CControlListener* getControlListener(const char* controlTagName) override;

    // VST3EditorDelegate
    bool open(VSTGUI::VST3Editor* editor, VSTGUI::CFrame* frame) override;
    void close(VSTGUI::VST3Editor* editor) override;

    // Custom view creators
    VSTGUI::CView* createKnob(const VSTGUI::UIAttributes& attributes);
    VSTGUI::CView* createMeter(const VSTGUI::UIAttributes& attributes);
    VSTGUI::CView* createSpectrum(const VSTGUI::UIAttributes& attributes);
    VSTGUI::CView* createPresetBrowser(const VSTGUI::UIAttributes& attributes);

    // Theme colors (Black + Pink)
    static const VSTGUI::CColor kColorBackground;      // #1A1A1A
    static const VSTGUI::CColor kColorPanel;           // #242424
    static const VSTGUI::CColor kColorPanelHighlight;  // #2E2E2E
    static const VSTGUI::CColor kColorPink;            // #FF2D9E
    static const VSTGUI::CColor kColorPinkBright;      // #FF6BC5
    static const VSTGUI::CColor kColorPinkDark;        // #CC007A
    static const VSTGUI::CColor kColorText;            // #FFFFFF
    static const VSTGUI::CColor kColorTextDim;         // #888888
    static const VSTGUI::CColor kColorMeterGreen;      // #00FF88
    static const VSTGUI::CColor kColorMeterYellow;     // #FFDD00
    static const VSTGUI::CColor kColorMeterRed;        // #FF3344;
    static const VSTGUI::CColor kColorBorder;          // #333333;

private:
    VSTGUI::SharedPointer<VSTGUI::CBitmap> mKnobBitmap;
    VSTGUI::SharedPointer<VSTGUI::CBitmap> mMeterBitmap;
};

} // namespace UI
} // namespace YCL