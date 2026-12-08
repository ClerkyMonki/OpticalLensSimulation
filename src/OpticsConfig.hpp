#pragma once

namespace optics {

struct OpticsConfig {
    static constexpr double kDefaultFocalLengthCm = 15.0;
    static constexpr double kMinFocalLengthCm = 5.0;
    static constexpr double kMaxFocalLengthCm = 35.0;

    static constexpr double kDefaultObjectDistanceCm = 10.0;
    static constexpr double kMinObjectDistanceCm = 2.0;
    static constexpr double kMaxObjectDistanceCm = 65.0;

    static constexpr double kDefaultObjectHeightCm = 4.0;
    static constexpr double kMinObjectHeightCm = 1.5;
    static constexpr double kMaxObjectHeightCm = 8.0;

    static constexpr double kFocusEpsilonCm = 0.25;

    static constexpr double kRayExtensionLengthCm = 60.0;

    static constexpr double kLoupeReadabilityMinMagnification = 1.6;

    static constexpr double kPresetLoupeFactor = 0.60;
    static constexpr double kPresetAtFocusFactor = 1.00;
    static constexpr double kPresetBetweenFAnd2FFactor = 1.50;
    static constexpr double kPresetBeyond2FFactor = 2.60;
};

struct SceneConfig {
    static constexpr int kWindowWidth = 1440;
    static constexpr int kWindowHeight = 860;
    static constexpr int kTargetFps = 60;

    static constexpr float kPixelsPerCm = 10.5f;
    static constexpr float kOpticalAxisY = 410.0f;
    static constexpr float kLensCenterX = 760.0f;
    static constexpr float kLensHalfHeightPx = 200.0f;
    static constexpr float kLensHalfThicknessPx = 14.0f;

    static constexpr float kHitTestRadiusPx = 28.0f;
    static constexpr float kArrowHeadLengthPx = 12.0f;
    static constexpr float kArrowHeadHalfWidthPx = 6.0f;
    static constexpr float kDashLengthPx = 8.0f;
    static constexpr float kGapLengthPx = 6.0f;

    static constexpr double kKeyboardMoveStepCm = 0.35;
    static constexpr double kKeyboardFocalStepCm = 0.25;
    static constexpr double kMouseWheelFocalStepCm = 0.5;

    static constexpr float kPanelPadding = 16.0f;
    static constexpr float kHudTopPanelWidth = 450.0f;
    static constexpr float kHudTopPanelHeight = 250.0f;
    static constexpr float kControlPanelWidth = 430.0f;
    static constexpr float kControlPanelHeight = 310.0f;
    static constexpr double kMinDesiredMagnification = 1.1;
    static constexpr double kMaxDesiredMagnification = 5.0;
    static constexpr float kSliderWidth = 260.0f;
    static constexpr float kSliderHeight = 14.0f;
    static constexpr float kPresetButtonWidth = 190.0f;
    static constexpr float kPresetButtonHeight = 32.0f;
};

}
