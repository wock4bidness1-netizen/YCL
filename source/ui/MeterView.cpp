#include "MeterView.h"
#include "vstgui/lib/cdrawcontext.h"
#include <algorithm>

using namespace VSTGUI;

namespace YCL {
namespace UI {

MeterView::MeterView(const CRect& size, CControlListener* listener, int32_t tag, bool horizontal)
    : CView(size), mTag(tag) {
    mType = horizontal ? Type::Horizontal : Type::Vertical;

    // Default colors (YCL theme)
    mColorGreen = CColor(0x00, 0xFF, 0x88, 0xFF);  // #00FF88
    mColorYellow = CColor(0xFF, 0xDD, 0x00, 0xFF); // #FFDD00
    mColorRed = CColor(0xFF, 0x33, 0x44, 0xFF);    // #FF3344
    mColorBackground = CColor(0x1A, 0x1A, 0x1A, 0xFF); // #1A1A1A

    // Register for timer updates (peak hold decay)
    registerTimer(50); // 20 FPS
}

void MeterView::setColors(const CColor& green, const CColor& yellow,
                          const CColor& red, const CColor& background) {
    mColorGreen = green;
    mColorYellow = yellow;
    mColorRed = red;
    mColorBackground = background;
    invalid();
}

void MeterView::setValue(float valueDb) {
    // Smooth meter ballistics
    float attackCoeff = 0.3f;  // Fast attack
    float releaseCoeff = 0.95f; // Slow release

    if (valueDb > mValueDb) {
        mValueDb = valueDb + (mValueDb - valueDb) * attackCoeff;
    } else {
        mValueDb = valueDb + (mValueDb - valueDb) * releaseCoeff;
    }

    // Peak hold
    if (valueDb > mPeakDb) {
        mPeakDb = valueDb;
        mPeakHoldTime = 1.5f; // Hold 1.5 seconds
    }

    invalid();
}

void MeterView::setLabel(const UTF8String& label) {
    mLabel = label;
    invalid();
}

void MeterView::draw(CDrawContext* context) {
    if (!context) return;

    CRect bounds = getViewSize();

    // Background
    context->setFillColor(mColorBackground);
    context->setFrameColor(CColor(0x33, 0x33, 0x33, 0xFF));
    context->drawRect(bounds, CDrawContext::kDrawFilledAndStroked);

    // Draw meter based on type
    if (mType == Type::Vertical) {
        drawVertical(context);
    } else {
        drawHorizontal(context);
    }

    // Draw label
    if (!mLabel.empty()) {
        CFontRef font = CFontDesc("Arial", 8, 0).getFont();
        if (font) {
            context->setFont(font);
            context->setFontColor(CColor(0x88, 0x88, 0x88, 0xFF));
            CPoint pos(bounds.left + 2, bounds.bottom - 12);
            context->drawString(mLabel, pos);
        }
    }

    // Draw dB scale on the side
    drawScale(context);
}

void MeterView::drawVertical(CDrawContext* context) {
    CRect bounds = getViewSize();
    bounds.inset(2, 2);

    int totalSegments = mNumSegments;
    float segmentHeight = (bounds.getHeight() - (totalSegments - 1) * mGap) / totalSegments;
    float segmentWidth = bounds.getWidth();

    int activeSegments = dbToSegment(mValueDb);
    int peakSegment = dbToSegment(mPeakDb);

    for (int i = 0; i < totalSegments; ++i) {
        // Bottom to top
        float y = bounds.bottom - (i + 1) * (segmentHeight + mGap);
        CRect segmentRect(bounds.left, y, bounds.right, y + segmentHeight);

        // Determine color
        CColor color;
        if (i <= activeSegments) {
            color = getColorForLevel(segmentToDb(i));
        } else {
            color = CColor(0x24, 0x24, 0x24, 0x80); // Dim inactive
        }

        context->setFillColor(color);
        context->drawRect(segmentRect, CDrawContext::kDrawFilled);
    }

    // Draw peak indicator
    if (peakSegment >= 0 && peakSegment < totalSegments) {
        float y = bounds.bottom - (peakSegment + 1) * (segmentHeight + mGap) + segmentHeight * 0.5f;
        context->setFrameColor(CColor(0xFF, 0xFF, 0xFF, 0xFF));
        context->setLineWidth(1.0);
        context->drawLine(CPoint(bounds.left, y), CPoint(bounds.right, y));
    }
}

void MeterView::drawHorizontal(CDrawContext* context) {
    CRect bounds = getViewSize();
    bounds.inset(2, 2);

    int totalSegments = mNumSegments;
    float segmentWidth = (bounds.getWidth() - (totalSegments - 1) * mGap) / totalSegments;
    float segmentHeight = bounds.getHeight();

    int activeSegments = dbToSegment(mValueDb);
    int peakSegment = dbToSegment(mPeakDb);

    for (int i = 0; i < totalSegments; ++i) {
        float x = bounds.left + i * (segmentWidth + mGap);
        CRect segmentRect(x, bounds.top, x + segmentWidth, bounds.bottom);

        CColor color;
        if (i <= activeSegments) {
            color = getColorForLevel(segmentToDb(i));
        } else {
            color = CColor(0x24, 0x24, 0x24, 0x80);
        }

        context->setFillColor(color);
        context->drawRect(segmentRect, CDrawContext::kDrawFilled);
    }

    // Peak indicator
    if (peakSegment >= 0 && peakSegment < totalSegments) {
        float x = bounds.left + peakSegment * (segmentWidth + mGap) + segmentWidth * 0.5f;
        context->setFrameColor(CColor(0xFF, 0xFF, 0xFF, 0xFF));
        context->setLineWidth(1.0);
        context->drawLine(CPoint(x, bounds.top), CPoint(x, bounds.bottom));
    }
}

CColor MeterView::getColorForLevel(float db) const {
    if (db <= kGreenMax) return mColorGreen;
    if (db <= kYellowMax) return mColorYellow;
    return mColorRed;
}

int MeterView::dbToSegment(float db) const {
    // Map -60..+6 dB to 0..mNumSegments-1
    float normalized = (db + 60.0f) / 66.0f;
    normalized = std::clamp(normalized, 0.0f, 1.0f);
    return static_cast<int>(normalized * (mNumSegments - 1));
}

float MeterView::segmentToDb(int segment) const {
    float normalized = static_cast<float>(segment) / (mNumSegments - 1);
    return normalized * 66.0f - 60.0f;
}

void MeterView::drawScale(CDrawContext* context) {
    // Draw dB markers on the right side
    CFontRef font = CFontDesc("Arial", 7, 0).getFont();
    if (!font) return;

    context->setFont(font);
    context->setFontColor(CColor(0x66, 0x66, 0x66, 0xFF));

    CRect bounds = getViewSize();
    const int markers[] = {0, -6, -12, -18, -24, -30, -40, -50, -60};

    for (int db : markers) {
        int seg = dbToSegment(static_cast<float>(db));
        float y = bounds.bottom - (seg + 1) * ((bounds.getHeight() - 4) / mNumSegments);

        char buf[8];
        snprintf(buf, sizeof(buf), "%d", db);
        UTF8String str(buf);

        CCoord w = font->getStringWidth(str);
        CPoint pos(bounds.right - w - 2, y + 3);
        context->drawString(str, pos);
    }
}

void MeterView::onTimer(CView* view) {
    // Peak hold decay
    if (mPeakHoldTime > 0.0f) {
        mPeakHoldTime -= 0.05f; // 50ms timer
        if (mPeakHoldTime <= 0.0f) {
            mPeakHoldTime = 0.0f;
            mPeakDb = mValueDb; // Fall back to current value
        }
        invalid();
    }
}

} // namespace UI
} // namespace YCL