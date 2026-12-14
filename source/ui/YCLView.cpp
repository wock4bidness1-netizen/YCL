#include "YCLView.h"
#include "vstgui/lib/cframe.h"
#include "vstgui/lib/ctimer.h"

namespace YCL {
namespace UI {

YCLView::YCLView(const VSTGUI::CRect& size, VSTGUI::IController* controller)
    : VSTGUI::CViewContainer(size)
    , mParentController(controller) {
    // Start meter update timer (30 FPS)
    mMeterUpdateTimer = VSTGUI::CTimer::setTimer(this, 33, [this](VSTGUI::CTimer*, void*) {
        updateMeters();
    });
}

YCLView::~YCLView() {
    if (mMeterUpdateTimer >= 0) {
        VSTGUI::CTimer::stopTimer(mMeterUpdateTimer);
    }
}

VSTGUI::CView* YCLView::verifyView(VSTGUI::CView* view, const VSTGUI::UIAttributes& attributes,
                                    VSTGUI::IUIDescription* description, VSTGUI::IController* controller) {
    // Let parent controller handle custom views
    if (mParentController) {
        return mParentController->verifyView(view, attributes, description, controller);
    }
    return view;
}

VSTGUI::CControlListener* YCLView::getControlListener(const char* controlTagName) {
    if (mParentController) {
        return mParentController->getControlListener(controlTagName);
    }
    return nullptr;
}

void YCLView::updateMeters() {
    // This would be called to update meter displays
    // The actual meter values come from the processor via parameter changes
    // For now, just invalidate to trigger redraw
    invalid();
}

} // namespace UI
} // namespace YCL