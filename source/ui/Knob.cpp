#include "Knob.h"
#include "vstgui/lib/cdrawcontext.h"
#include "vstgui/lib/cfont.h"
#include "vstgui/lib/cgraphicspath.h"
#include <cmath>
#include <cstdio>

using namespace VSTGUI;

namespace YCL {
namespace UI {

Knob::Knob(const CRect& size, CControlListener* listener, int32_t tag)
    : CKnob(size, listener, tag) {
    // Default style
    setWheelInc(0.01);
    setZoomFactor(2.0);

    // Fonts
    mValueFont = CFontDesc("Arial", 11, CFontDesc::kBold).getFont();
    mLabelFont = CFontDesc("Arial", 9, 0).getFont();
}

void Knob::setColor(ColorRole role, const CColor& color) {
    if (static_cast<int>(role) < 4) {
        mColors[static_cast<int>(role)] = color;
        invalid();
    }
}

void Knob::setLabel(const UTF8String& label) {
    mLabel = label;
    invalid();
}

void Knob::setRange(double min, double max) {
    mMinValue = min;
    mMaxValue = max;
    setMin(min);
    setMax(max);
}

void Knob::setPrecision(int precision) {
    mPrecision = precision;
}

UTF8String Knob::formatValue(double value) const {
    char buffer[64];
    if (mPrecision == 0) {
        snprintf(buffer, sizeof(buffer), "%.0f", value);
    } else {
        snprintf(buffer, sizeof(buffer), "%.*f", mPrecision, value);
    }
    return UTF8String(buffer);
}

void Knob::draw(CDrawContext* context) {
    if (!context) return;

    // Draw background track
    drawTrack(context);

    // Draw indicator (knob position)
    drawIndicator(context);

    // Draw value text
    if (mDrawValue) {
        drawValueText(context);
    }

    // Draw label
    if (mDrawLabel && !mLabel.empty()) {
        drawLabelText(context);
    }
}

void Knob::drawTrack(CDrawContext* context) {
    CRect bounds = getViewSize();
    bounds.inset(4, 4);

    CColor trackColor = mColors[static_cast<int>(ColorRole::Track)];
    context->setFillColor(trackColor);
    context->setFrameColor(CColor(0x1A, 0x1A, 0x1A, 0xFF)); // Border

    // Draw circular track
    CCoord radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    CPoint center = bounds.getCenter();
    context->drawEllipse(CRect(center.x - radius, center.y - radius,
                               center.x + radius, center.y + radius),
                         CDrawContext::kDrawFilledAndStroked);
}

void Knob::drawIndicator(CDrawContext* context) {
    CRect bounds = getViewSize();
    bounds.inset(4, 4);

    CPoint center = bounds.getCenter();
    CCoord radius = std::min(bounds.getWidth(), bounds.getHeight()) * 0.5f - 6;

    // Calculate angle from value
    double angle = valueToAngle(getValue());

    // Indicator line
    CColor indicatorColor = mColors[static_cast<int>(ColorRole::Indicator)];
    context->setFrameColor(indicatorColor);
    context->setLineWidth(3.0);
    context->setLineStyle(CDrawContext::kLineSolid);

    CPoint end(
        center.x + radius * std::cos(angle),
        center.y + radius * std::sin(angle)
    );

    context->drawLine(center, end);

    // Center dot
    context->setFillColor(indicatorColor);
    context->drawEllipse(CRect(center.x - 4, center.y - 4, center.x + 4, center.y + 4),
                         CDrawContext::kDrawFilled);
}

void Knob::drawValueText(CDrawContext* context) {
    CRect bounds = getViewSize();

    UTF8String valueStr = formatValue(getDisplayValue());

    if (mValueFont) {
        context->setFont(mValueFont);
        context->setFontColor(mColors[static_cast<int>(ColorRole::ValueText)]);

        CCoord textWidth = mValueFont->getStringWidth(valueStr);
        CPoint pos(bounds.getCenter().x - textWidth * 0.5f,
                   bounds.bottom - 20 + mValueOffset);

        context->drawString(valueStr, pos);
    }
}

void Knob::drawLabelText(CDrawContext* context) {
    CRect bounds = getViewSize();

    if (mLabelFont) {
        context->setFont(mLabelFont);
        context->setFontColor(mColors[static_cast<int>(ColorRole::LabelText)]);

        CCoord textWidth = mLabelFont->getStringWidth(mLabel);
        CPoint pos(bounds.getCenter().x - textWidth * 0.5f, bounds.top + 2);

        context->drawString(mLabel, pos);
    }
}

double Knob::valueToAngle(double value) const {
    // Map value to angle: -135° to +135° (270° range)
    double normalized = (value - mMinValue) / (mMaxValue - mMinValue);
    normalized = std::clamp(normalized, 0.0, 1.0);

    // Start at -135° (7 o'clock), end at +135° (5 o'clock)
    double startAngle = -135.0 * M_PI / 180.0;
    double endAngle = 135.0 * M_PI / 180.0;

    return startAngle + normalized * (endAngle - startAngle);
}

} // namespace UI
} // namespace YCL