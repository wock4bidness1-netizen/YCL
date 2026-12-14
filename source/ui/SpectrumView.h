#pragma once
#include "vstgui/lib/cview.h"
#include "vstgui/lib/cdrawcontext.h"

namespace YCL {
namespace UI {

class SpectrumView : public VSTGUI::CView {
public:
    static constexpr int kBands = 32;

    SpectrumView(const VSTGUI::CRect& size);
    ~SpectrumView() override = default;

    void setColors(VSTGUI::CColor primary, VSTGUI::CColor dark, VSTGUI::CColor bg);
    void setSpectrumData(const float* dbValues, int count);

    // CView
    void draw(VSTGUI::CDrawContext* context) override;

private:
    VSTGUI::CColor mPrimary, mDark, mBg;
    std::array<float, kBands> mBandLevels;
    std::array<float, kBands> mPeakLevels;
    std::array<float, kBands> mPeakHoldTimes;
};

} // namespace UI
} // namespace YCL