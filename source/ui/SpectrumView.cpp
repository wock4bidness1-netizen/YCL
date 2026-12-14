#include "SpectrumView.h"
#include "vstgui/lib/cdrawcontext.h"
#include "vstgui/lib/cfont.h"
#include <algorithm>

namespace YCL {
namespace UI {

SpectrumView::SpectrumView(const VSTGUI::CRect& size)
    : VSTGUI::CView(size)
    , mPrimary(255, 20, 147, 255)
    , mDark(180, 15, 100, 255)
    , mBg(30, 30, 36, 255) {
    mBandLevels.fill(-60.0f);
    mPeakLevels.fill(-60.0f);
    mPeakHoldTimes.fill(0.0f);
}

void SpectrumView::setColors(VSTGUI::CColor primary, VSTGUI::CColor dark, VSTGUI::CColor bg) {
    mPrimary = primary;
    mDark = dark;
    mBg = bg;
    invalid();
}

void SpectrumView::setSpectrumData(const float* dbValues, int count) {
    int n = std::min(count, kBands);
    for (int i = 0; i < n; ++i) {
        float db = std::clamp(dbValues[i], -60.0f, 0.0f);
        mBandLevels[i] = db + (mBandLevels[i] - db) * 0.3f;
        if (db > mPeakLevels[i]) {
            mPeakLevels[i] = db;
            mPeakHoldTimes[i] = 0.5f;
        }
    }
    invalid();
}

void SpectrumView::draw(VSTGUI::CDrawContext* context) {
    VSTGUI::CRect rect = getViewSize();
    context->setFillColor(mBg);
    context->drawRect(rect, VSTGUI::kDrawFilled);

    float width = rect.getWidth();
    float height = rect.getHeight();
    float barWidth = width / kBands * 0.75f;
    float gap = width / kBands * 0.25f;
    float x = rect.left + gap * 0.5f;

    for (int i = 0; i < kBands; ++i) {
        float normalized = (mBandLevels[i] + 60.0f) / 60.0f;
        normalized = std::clamp(normalized, 0.0f, 1.0f);
        float barHeight = normalized * (height - 8);

        float peakNorm = (mPeakLevels[i] + 60.0f) / 60.0f;
        peakNorm = std::clamp(peakNorm, 0.0f, 1.0f);
        float peakY = rect.bottom - 4 - peakNorm * (height - 8);

        VSTGUI::CRect barRect(x, rect.bottom - 4 - barHeight, x + barWidth, rect.bottom - 4);
        VSTGUI::CGraphicsPath* path = context->createGraphicsPath();
        if (path) {
            path->addRect(barRect);
            VSTGUI::CGradient gradient(VSTGUI::CGradient::kLinear);
            gradient.addColorStop(0.0, mPrimary);
            gradient.addColorStop(1.0, mDark);
            context->fillGraphicsPath(path, gradient);
            path->forget();
        }

        if (mPeakHoldTimes[i] > 0.0f) {
            VSTGUI::CRect peakRect(x - 1, peakY - 1, x + barWidth + 1, peakY + 1);
            context->setFillColor(VSTGUI::CColor(255, 200, 220, 255));
            context->drawRect(peakRect, VSTGUI::kDrawFilled);
        }

        x += barWidth + gap;
    }

    VSTGUI::CFontRef font = VSTGUI::CFontDesc("Segoe UI", 7, VSTGUI::kFontAntialias).getFontHandle();
    context->setFont(font);
    context->setFontColor(VSTGUI::CColor(120, 120, 130, 255));

    const char* freqLabels[] = {"20", "50", "100", "200", "500", "1k", "2k", "5k", "10k", "20k"};
    int labelIndices[] = {0, 3, 5, 7, 9, 11, 13, 15, 18, 22};

    for (int idx = 0; idx < 10; ++idx) {
        int band = labelIndices[idx];
        float labelX = rect.left + (band + 0.5f) * (width / kBands);
        VSTGUI::CRect labelRect(labelX - 15, rect.bottom - 14, labelX + 15, rect.bottom - 2);
        context->drawString(freqLabels[idx], labelRect, VSTGUI::kCenterText);
    }

    context->setFrameColor(VSTGUI::CColor(60, 60, 70, 255));
    context->setLineWidth(1);
    context->drawRect(rect, VSTGUI::kDrawStroked);
}

} // namespace UI
} // namespace YCL