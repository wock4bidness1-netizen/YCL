#pragma once
#include "vstgui/lib/controls/cknob.h"
#include "vstgui/lib/cfont.h"
#include "vstgui/lib/cstring.h"

namespace YCL {
namespace UI {

class Knob : public VSTGUI::CKnob {
public:
    enum class ColorRole {
        Track,
        Indicator,
        ValueText,
        LabelText
    };

    Knob(const VSTGUI::CRect& size, VSTGUI::CControlListener* listener, int32_t tag);
    ~Knob() override = default;

    // Drawing
    void draw(VSTGUI::CDrawContext* context) override;

    // Configuration
    void setColor(ColorRole role, const VSTGUI::CColor& color);
    void setLabel(const VSTGUI::UTF8String& label);
    void setRange(double min, double max);
    void setPrecision(int precision);

    // Value formatting
    virtual VSTGUI::UTF8String formatValue(double value) const;

protected:
    // Colors
    VSTGUI::CColor mColors[4] = {
        VSTGUI::CColor(0x33, 0x33, 0x33, 0xFF), // Track
        VSTGUI::CColor(0xFF, 0x2D, 0x9E, 0xFF), // Indicator (Pink)
        VSTGUI::CColor(0xFF, 0xFF, 0xFF, 0xFF), // ValueText
        VSTGUI::CColor(0x88, 0x88, 0x88, 0xFF)  // LabelText
    };

    VSTGUI::UTF8String mLabel;
    double mMinValue = 0.0;
    double mMaxValue = 1.0;
    int mPrecision = 1;

    // Fonts
    VSTGUI::CFontRef mValueFont = nullptr;
    VSTGUI::CFontRef mLabelFont = nullptr;

    // Layout
    bool mDrawValue = true;
    bool mDrawLabel = true;
    float mValueOffset = 0.0f;

    void drawTrack(VSTGUI::CDrawContext* context);
    void drawIndicator(VSTGUI::CDrawContext* context);
    void drawValueText(VSTGUI::CDrawContext* context);
    void drawLabelText(VSTGUI::CDrawContext* context);
    double valueToAngle(double value) const;
};

} // namespace UI
} // namespace YCL