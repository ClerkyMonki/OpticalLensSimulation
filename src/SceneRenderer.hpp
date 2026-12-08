#pragma once

#include "OpticsEngine.hpp"

#include <raylib.h>
#include <string>

namespace optics {

struct InteractionState {
    double focalLengthCm = OpticsConfig::kDefaultFocalLengthCm;
    double objectDistanceCm = OpticsConfig::kDefaultObjectDistanceCm;
    double objectHeightCm = OpticsConfig::kDefaultObjectHeightCm;
    double desiredMagnification = 2.0;
    float lensScreenX = SceneConfig::kLensCenterX;

    bool draggingObject = false;
    bool draggingLens = false;
    bool draggingFocalSlider = false;
    bool draggingDistanceSlider = false;
    bool draggingHeightSlider = false;
    bool draggingMagnificationSlider = false;

    std::string focusFitMessage;
    bool focusFitSucceeded = false;
    bool reportJustExported = false;
    double reportBannerTimerSec = 0.0;
};

class SceneRenderer {
public:
    SceneRenderer() = default;
    ~SceneRenderer();

    SceneRenderer(const SceneRenderer&) = delete;
    SceneRenderer& operator=(const SceneRenderer&) = delete;

    void Init();

    void Shutdown();

    void HandleInput(InteractionState& state, double dtSec);

    void Render(const InteractionState& state,
                const OpticsResult& result,
                const std::array<CharacteristicRay, 3>& rays) const;

private:
    Font uiFont_{};
    bool hasCustomFont_ = false;

    static constexpr float kFontSizeMain = 18.0f;
    static constexpr float kFontSizeSmall = 15.0f;
    static constexpr float kFontSizeTitle = 22.0f;
    static constexpr float kFontSpacing = 1.0f;

    [[nodiscard]] Vector2 ToScreen(const Vec2d& opticalCm, float lensScreenX) const;
    void DrawTextRu(const std::string& text, Vector2 pos, float fontSize, Color color) const;
    void DrawDashedLine(Vector2 p1, Vector2 p2, float thickness, Color color) const;
    void DrawArrow(Vector2 base, Vector2 tip, float thickness, Color color, bool dashed) const;

    void DrawOpticalAxisAndMarkers(const InteractionState& state, const OpticsResult& result) const;
    void DrawThinLens(float lensScreenX) const;
    void DrawObjectAndCipher(const InteractionState& state, const OpticsResult& result) const;
    void DrawImageAndCipher(const InteractionState& state, const OpticsResult& result) const;
    void DrawCharacteristicRays(const InteractionState& state,
                                const std::array<CharacteristicRay, 3>& rays) const;
    void DrawTelemetryHud(const OpticsResult& result) const;
    void DrawRayLegend() const;
    void DrawControlPanel(const InteractionState& state) const;
};

}
