#pragma once
#include "vstgui/lib/cview.h"
#include "vstgui/lib/cdrawcontext.h"
#include "vstgui/lib/cstring.h"
#include "YCLParameters.h"

namespace YCL {
namespace UI {

class MeterView : public VSTGUI::CView {
public:
    MeterView(const VSTGUI::CRect& size, VSTGUI::CControlListener* listener, int32_t tag, bool horizontal = false);
    ~MeterView() override = default;

    // CView
    void draw(VSTGUI::CDrawContext* context) override;
    void onTimer(VSTGUI::CView* view) override; // For animation

    // Configuration
    void setColors(const VSTGUI::CColor& green, const VSTGUI::CColor& yellow,
                   const VSTGUI::CColor& red, const VSTGUI::CColor& background);
    void setValue(float valueDb); // -60 to +6 dB
    void setLabel(const VSTGUI::UTF8String& label);

    // Meter type
    enum class Type { Vertical, Horizontal };
    void setType(Type type) { mType = type; }

protected:
    int32_t mTag = -1;
    Type mType = Type::Vertical;

    // Colors
    VSTGUI::CColor mColorGreen;
    VSTGUI::CColor mColorYellow;
    VSTGUI::CColor mColorRed;
    VSTGUI::CColor mColorBackground;

    // State
    float mValueDb = -60.0f;      // Current value
    float mPeakDb = -60.0f;       // Peak hold
    float mPeakHoldTime = 0.0f;   // Peak hold timer
    VSTGUI::UTF8String mLabel;

    // Layout
    int mNumSegments = 40;
    float mSegmentHeight = 0.0f;
    float mSegmentWidth = 0.0f;
    float mGap = 1.0f;

    // Thresholds
    static constexpr float kGreenMax = -18.0f;
    static constexpr float kYellowMax = -6.0f;

    void drawVertical(VSTGUI::CDrawContext* context);
    void drawHorizontal(VSTGUI::CDrawContext* context);
    VSTGUI::CColor getColorForLevel(float db) const;
    int dbToSegment(float db) const;
};

} // namespace UI
} // namespace YCL