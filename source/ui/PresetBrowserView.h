#pragma once
#include "vstgui/lib/cviewcontainer.h"
#include "vstgui/lib/controls/ctextbutton.h"
#include "vstgui/lib/cdrawcontext.h"

namespace YCL {
namespace UI {

class PresetBrowserView : public VSTGUI::CViewContainer {
public:
    PresetBrowserView(const VSTGUI::CRect& size);
    ~PresetBrowserView() override = default;

    // CView
    void draw(VSTGUI::CDrawContext* context) override;

private:
    void createPresetButtons();
};

} // namespace UI
} // namespace YCL