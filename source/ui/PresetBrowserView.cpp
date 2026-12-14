#include "PresetBrowserView.h"
#include "vstgui/lib/cdrawcontext.h"
#include "vstgui/lib/cfont.h"
#include "vstgui/lib/controls/ctextbutton.h"

namespace YCL {
namespace UI {

PresetBrowserView::PresetBrowserView(const VSTGUI::CRect& size)
    : VSTGUI::CViewContainer(size) {
    setBackgroundColor(VSTGUI::CColor(30, 30, 36, 255));
    createPresetButtons();
}

void PresetBrowserView::createPresetButtons() {
    const char* names[5] = {"Rap Vocal", "Pop Vocal", "Ballad", "Spoken Word", "Default"};
    float y = 5.0f;
    float btnHeight = 28.0f;

    for (int i = 0; i < 5; ++i) {
        auto* btn = new VSTGUI::CTextButton(VSTGUI::CRect(5, y, getViewSize().getWidth() - 5, y + btnHeight));
        btn->setTitle(names[i]);
        btn->setFont(VSTGUI::CFontDesc("Segoe UI", 10, VSTGUI::kFontAntialias).getFontHandle());
        btn->setFontColor(VSTGUI::CColor(230, 230, 240, 255));
        btn->setBackColor(VSTGUI::CColor(45, 45, 55, 255));
        btn->setFrameColor(VSTGUI::CColor(255, 20, 147, 100));
        btn->setTag(1000 + i);
        btn->setListener(this);
        addView(btn);
        y += btnHeight + 2.0f;
    }
}

void PresetBrowserView::draw(VSTGUI::CDrawContext* context) {
    VSTGUI::CRect rect = getViewSize();

    // Title
    VSTGUI::CFontRef font = VSTGUI::CFontDesc("Segoe UI", 11, VSTGUI::kFontAntialias | VSTGUI::kFontBold).getFontHandle();
    context->setFont(font);
    context->setFontColor(VSTGUI::CColor(255, 100, 180, 255));
    VSTGUI::CRect titleRect(rect.left + 5, rect.top + 2, rect.right - 5, rect.top + 20);
    context->drawString("Presets", titleRect, VSTGUI::kLeftText);

    // Separator
    context->setFrameColor(VSTGUI::CColor(60, 60, 70, 255));
    context->setLineWidth(1);
    context->drawLine(VSTGUI::CPoint(rect.left + 5, rect.top + 22), VSTGUI::CPoint(rect.right - 5, rect.top + 22));

    // Draw child views
    VSTGUI::CViewContainer::draw(context);
}

} // namespace UI
} // namespace YCL