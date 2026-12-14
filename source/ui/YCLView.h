#pragma once
#include "vstgui/lib/cviewcontainer.h"
#include "vstgui/lib/cdrawcontext.h"
#include "vstgui/uidescription/iuidescription.h"

namespace YCL {
namespace UI {

class YCLView : public VSTGUI::CViewContainer,
                public VSTGUI::IController {
public:
    YCLView(const VSTGUI::CRect& size, VSTGUI::IController* controller);
    ~YCLView() override = default;

    // IController
    VSTGUI::CView* verifyView(VSTGUI::CView* view, const VSTGUI::UIAttributes& attributes,
                              VSTGUI::IUIDescription* description, VSTGUI::IController* controller) override;
    VSTGUI::CControlListener* getControlListener(const char* controlTagName) override;

    // Update meters from processor (called via timer)
    void updateMeters();

private:
    VSTGUI::IController* mParentController = nullptr;
    int mMeterUpdateTimer = -1;
};

} // namespace UI
} // namespace YCL