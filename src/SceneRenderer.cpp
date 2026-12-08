#include "SceneRenderer.hpp"
#include "ReportGenerator.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <iomanip>
#include <sstream>
#include <vector>

namespace optics {

namespace {

constexpr Color kColorBackground{18, 22, 30, 255};
constexpr Color kColorGrid{32, 39, 52, 255};
constexpr Color kColorAxis{140, 155, 178, 255};
constexpr Color kColorLensFill{110, 195, 255, 55};
constexpr Color kColorLensStroke{130, 210, 255, 255};
constexpr Color kColorFocusMarker{255, 206, 86, 255};
constexpr Color kColorObject{90, 220, 160, 255};
constexpr Color kColorImageReal{255, 115, 130, 255};
constexpr Color kColorImageVirtual{190, 145, 255, 235};
constexpr Color kColorRayParallel{255, 165, 60, 240};
constexpr Color kColorRayCenter{80, 210, 255, 240};
constexpr Color kColorRayFocus{120, 235, 130, 240};
constexpr Color kColorPanelBg{26, 31, 43, 230};
constexpr Color kColorPanelBorder{66, 78, 102, 255};
constexpr Color kColorTextMain{235, 240, 248, 255};
constexpr Color kColorTextMuted{160, 172, 192, 255};
constexpr Color kColorAccent{96, 182, 255, 255};
constexpr Color kColorSuccess{82, 232, 145, 255};
constexpr Color kColorWarning{255, 196, 72, 255};

std::string FormatFloat(double value, int precision = 2) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(precision) << value;
    return os.str();
}

struct ControlLayout {
    Rectangle panel{};
    Rectangle sliderDistance{};
    Rectangle sliderFocal{};
    Rectangle sliderHeight{};
    Rectangle sliderMagnification{};
    std::array<Rectangle, 4> presetButtons{};
    Rectangle fitFocusButton{};
    Rectangle exportButton{};
};

ControlLayout ComputeControlLayout() {
    ControlLayout layout{};
    const float pad = SceneConfig::kPanelPadding;
    const float w = SceneConfig::kControlPanelWidth;
    const float h = SceneConfig::kControlPanelHeight;
    layout.panel = Rectangle{pad, static_cast<float>(SceneConfig::kWindowHeight) - h - pad, w, h};

    const float sliderX = layout.panel.x + 150.0f;
    layout.sliderDistance = Rectangle{sliderX, layout.panel.y + 38.0f, SceneConfig::kSliderWidth, SceneConfig::kSliderHeight};
    layout.sliderFocal = Rectangle{sliderX, layout.panel.y + 72.0f, SceneConfig::kSliderWidth, SceneConfig::kSliderHeight};
    layout.sliderHeight = Rectangle{sliderX, layout.panel.y + 106.0f, SceneConfig::kSliderWidth, SceneConfig::kSliderHeight};

    const float btnW = SceneConfig::kPresetButtonWidth;
    const float btnH = SceneConfig::kPresetButtonHeight;
    const float btnStartX = layout.panel.x + 16.0f;
    const float row1Y = layout.panel.y + 138.0f;
    const float row2Y = row1Y + btnH + 8.0f;

    layout.presetButtons[0] = Rectangle{btnStartX, row1Y, btnW, btnH};
    layout.presetButtons[1] = Rectangle{btnStartX + btnW + 14.0f, row1Y, btnW, btnH};
    layout.presetButtons[2] = Rectangle{btnStartX, row2Y, btnW, btnH};
    layout.presetButtons[3] = Rectangle{btnStartX + btnW + 14.0f, row2Y, btnW, btnH};

    const float magnificationSliderX = layout.panel.x + 225.0f;
    layout.sliderMagnification = Rectangle{magnificationSliderX, layout.panel.y + 224.0f,
                                           w - 225.0f - 20.0f, SceneConfig::kSliderHeight};
    layout.fitFocusButton = Rectangle{btnStartX, layout.panel.y + 249.0f, btnW, btnH};

    layout.exportButton = Rectangle{
        static_cast<float>(SceneConfig::kWindowWidth) - 230.0f - pad,
        static_cast<float>(SceneConfig::kWindowHeight) - 46.0f - pad,
        230.0f,
        46.0f
    };

    return layout;
}

double SliderValueFromMouse(float mouseX, const Rectangle& track, double minVal, double maxVal) {
    const float t = std::clamp((mouseX - track.x) / track.width, 0.0f, 1.0f);
    return minVal + static_cast<double>(t) * (maxVal - minVal);
}

}

SceneRenderer::~SceneRenderer() {
    Shutdown();
}

void SceneRenderer::Init() {
    std::vector<int> codepoints;
    for (int cp = 0x0020; cp <= 0x007E; ++cp) {
        codepoints.push_back(cp);
    }
    for (int cp = 0x0400; cp <= 0x04FF; ++cp) {
        codepoints.push_back(cp);
    }
    codepoints.push_back(0x2248);
    codepoints.push_back(0x2192);
    codepoints.push_back(0x00D7);
    codepoints.push_back(0x2212);
    codepoints.push_back(0x221E);
    codepoints.push_back(0x03B5);

    const std::array<const char*, 4> candidateFonts{
        "C:/Windows/Fonts/segoeui.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "C:/Windows/Fonts/tahoma.ttf",
        "C:/Windows/Fonts/DejaVuSans.ttf"
    };

    for (const char* path : candidateFonts) {
        if (std::filesystem::exists(path)) {
            uiFont_ = LoadFontEx(path, 24, codepoints.data(), static_cast<int>(codepoints.size()));
            if (uiFont_.texture.id != 0) {
                SetTextureFilter(uiFont_.texture, TEXTURE_FILTER_BILINEAR);
                hasCustomFont_ = true;
                break;
            }
        }
    }

    if (!hasCustomFont_) {
        uiFont_ = GetFontDefault();
    }
}

void SceneRenderer::Shutdown() {
    if (hasCustomFont_) {
        UnloadFont(uiFont_);
        hasCustomFont_ = false;
    }
}

Vector2 SceneRenderer::ToScreen(const Vec2d& opticalCm, float lensScreenX) const {
    return Vector2{
        lensScreenX + static_cast<float>(opticalCm.x) * SceneConfig::kPixelsPerCm,
        SceneConfig::kOpticalAxisY - static_cast<float>(opticalCm.y) * SceneConfig::kPixelsPerCm
    };
}

void SceneRenderer::DrawTextRu(const std::string& text, Vector2 pos, float fontSize, Color color) const {
    DrawTextEx(uiFont_, text.c_str(), pos, fontSize, kFontSpacing, color);
}

void SceneRenderer::DrawDashedLine(Vector2 p1, Vector2 p2, float thickness, Color color) const {
    const float dx = p2.x - p1.x;
    const float dy = p2.y - p1.y;
    const float len = std::hypot(dx, dy);
    if (len < 1.0f) {
        return;
    }

    const float ux = dx / len;
    const float uy = dy / len;
    const float step = SceneConfig::kDashLengthPx + SceneConfig::kGapLengthPx;

    for (float d = 0.0f; d < len; d += step) {
        const float segEnd = std::min(d + SceneConfig::kDashLengthPx, len);
        const Vector2 a{p1.x + ux * d, p1.y + uy * d};
        const Vector2 b{p1.x + ux * segEnd, p1.y + uy * segEnd};
        DrawLineEx(a, b, thickness, color);
    }
}

void SceneRenderer::DrawArrow(Vector2 base, Vector2 tip, float thickness, Color color, bool dashed) const {
    if (dashed) {
        DrawDashedLine(base, tip, thickness, color);
    } else {
        DrawLineEx(base, tip, thickness, color);
    }

    const float dx = tip.x - base.x;
    const float dy = tip.y - base.y;
    const float len = std::hypot(dx, dy);
    if (len < 2.0f) {
        return;
    }

    const float ux = dx / len;
    const float uy = dy / len;
    const float px = -uy;
    const float py = ux;

    const Vector2 headBase{
        tip.x - ux * SceneConfig::kArrowHeadLengthPx,
        tip.y - uy * SceneConfig::kArrowHeadLengthPx
    };
    const Vector2 left{
        headBase.x + px * SceneConfig::kArrowHeadHalfWidthPx,
        headBase.y + py * SceneConfig::kArrowHeadHalfWidthPx
    };
    const Vector2 right{
        headBase.x - px * SceneConfig::kArrowHeadHalfWidthPx,
        headBase.y - py * SceneConfig::kArrowHeadHalfWidthPx
    };

    DrawTriangle(tip, right, left, color);
}

void SceneRenderer::HandleInput(InteractionState& state, double dtSec) {
    if (state.reportBannerTimerSec > 0.0) {
        state.reportBannerTimerSec = std::max(0.0, state.reportBannerTimerSec - dtSec);
        if (state.reportBannerTimerSec == 0.0) {
            state.reportJustExported = false;
        }
    }

    const ControlLayout layout = ComputeControlLayout();
    const Vector2 mouse = GetMousePosition();
    const bool mousePressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    const double previousDistanceCm = state.objectDistanceCm;
    const double previousFocalLengthCm = state.focalLengthCm;
    const double previousDesiredMagnification = state.desiredMagnification;

    if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) {
        state.objectDistanceCm += SceneConfig::kKeyboardMoveStepCm;
    }
    if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) {
        state.objectDistanceCm -= SceneConfig::kKeyboardMoveStepCm;
    }
    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W)) {
        state.focalLengthCm += SceneConfig::kKeyboardFocalStepCm;
    }
    if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S)) {
        state.focalLengthCm -= SceneConfig::kKeyboardFocalStepCm;
    }

    const float wheel = GetMouseWheelMove();
    if (std::abs(wheel) > 0.01f) {
        state.focalLengthCm += static_cast<double>(wheel) * SceneConfig::kMouseWheelFocalStepCm;
    }

    if (IsKeyPressed(KEY_ONE)) {
        state.objectDistanceCm = state.focalLengthCm * OpticsConfig::kPresetLoupeFactor;
    } else if (IsKeyPressed(KEY_TWO)) {
        state.objectDistanceCm = state.focalLengthCm * OpticsConfig::kPresetAtFocusFactor;
    } else if (IsKeyPressed(KEY_THREE)) {
        state.objectDistanceCm = state.focalLengthCm * OpticsConfig::kPresetBetweenFAnd2FFactor;
    } else if (IsKeyPressed(KEY_FOUR)) {
        state.objectDistanceCm = state.focalLengthCm * OpticsConfig::kPresetBeyond2FFactor;
    } else if (IsKeyPressed(KEY_R)) {
        state.reportJustExported = ReportGenerator::ExportControlReport(
            "optics_report.txt", "optics_report.csv", state.focalLengthCm, state.objectHeightCm);
        state.reportBannerTimerSec = 3.5;
    }

    if (mousePressed) {
        if (CheckCollisionPointRec(mouse, layout.sliderDistance)) {
            state.draggingDistanceSlider = true;
        } else if (CheckCollisionPointRec(mouse, layout.sliderFocal)) {
            state.draggingFocalSlider = true;
        } else if (CheckCollisionPointRec(mouse, layout.sliderHeight)) {
            state.draggingHeightSlider = true;
        } else if (CheckCollisionPointRec(mouse, layout.sliderMagnification)) {
            state.draggingMagnificationSlider = true;
        } else if (CheckCollisionPointRec(mouse, layout.presetButtons[0])) {
            state.objectDistanceCm = state.focalLengthCm * OpticsConfig::kPresetLoupeFactor;
        } else if (CheckCollisionPointRec(mouse, layout.presetButtons[1])) {
            state.objectDistanceCm = state.focalLengthCm * OpticsConfig::kPresetAtFocusFactor;
        } else if (CheckCollisionPointRec(mouse, layout.presetButtons[2])) {
            state.objectDistanceCm = state.focalLengthCm * OpticsConfig::kPresetBetweenFAnd2FFactor;
        } else if (CheckCollisionPointRec(mouse, layout.presetButtons[3])) {
            state.objectDistanceCm = state.focalLengthCm * OpticsConfig::kPresetBeyond2FFactor;
        } else if (CheckCollisionPointRec(mouse, layout.exportButton)) {
            state.reportJustExported = ReportGenerator::ExportControlReport(
                "optics_report.txt", "optics_report.csv", state.focalLengthCm, state.objectHeightCm);
            state.reportBannerTimerSec = 3.5;
        } else if (!CheckCollisionPointRec(mouse, layout.panel)) {
            const float objX = state.lensScreenX - static_cast<float>(state.objectDistanceCm) * SceneConfig::kPixelsPerCm;
            if (std::abs(mouse.x - objX) <= SceneConfig::kHitTestRadiusPx &&
                mouse.y >= SceneConfig::kOpticalAxisY - static_cast<float>(state.objectHeightCm) * SceneConfig::kPixelsPerCm - 30.0f &&
                mouse.y <= SceneConfig::kOpticalAxisY + 30.0f) {
                state.draggingObject = true;
            } else if (std::abs(mouse.x - state.lensScreenX) <= SceneConfig::kHitTestRadiusPx &&
                       std::abs(mouse.y - SceneConfig::kOpticalAxisY) <= SceneConfig::kLensHalfHeightPx) {
                state.draggingLens = true;
            }
        }
    }

    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        state.draggingObject = false;
        state.draggingLens = false;
        state.draggingDistanceSlider = false;
        state.draggingFocalSlider = false;
        state.draggingHeightSlider = false;
        state.draggingMagnificationSlider = false;
    }

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        if (state.draggingDistanceSlider) {
            state.objectDistanceCm = SliderValueFromMouse(
                mouse.x, layout.sliderDistance, OpticsConfig::kMinObjectDistanceCm, OpticsConfig::kMaxObjectDistanceCm);
        } else if (state.draggingFocalSlider) {
            state.focalLengthCm = SliderValueFromMouse(
                mouse.x, layout.sliderFocal, OpticsConfig::kMinFocalLengthCm, OpticsConfig::kMaxFocalLengthCm);
        } else if (state.draggingHeightSlider) {
            state.objectHeightCm = SliderValueFromMouse(
                mouse.x, layout.sliderHeight, OpticsConfig::kMinObjectHeightCm, OpticsConfig::kMaxObjectHeightCm);
        } else if (state.draggingMagnificationSlider) {
            const double value = SliderValueFromMouse(
                mouse.x, layout.sliderMagnification, SceneConfig::kMinDesiredMagnification,
                SceneConfig::kMaxDesiredMagnification);
            state.desiredMagnification = std::round(value * 10.0) / 10.0;
        } else if (state.draggingObject) {
            const double newDistCm = static_cast<double>(state.lensScreenX - mouse.x) / SceneConfig::kPixelsPerCm;
            state.objectDistanceCm = newDistCm;
        } else if (state.draggingLens) {
            const float objScreenX = state.lensScreenX - static_cast<float>(state.objectDistanceCm) * SceneConfig::kPixelsPerCm;
            const float clampedLensX = std::clamp(mouse.x, 420.0f, 1080.0f);
            state.lensScreenX = clampedLensX;
            state.objectDistanceCm = static_cast<double>(state.lensScreenX - objScreenX) / SceneConfig::kPixelsPerCm;
        }
    }

    state.focalLengthCm = std::clamp(state.focalLengthCm, OpticsConfig::kMinFocalLengthCm, OpticsConfig::kMaxFocalLengthCm);
    state.objectDistanceCm = std::clamp(state.objectDistanceCm, OpticsConfig::kMinObjectDistanceCm, OpticsConfig::kMaxObjectDistanceCm);
    state.objectHeightCm = std::clamp(state.objectHeightCm, OpticsConfig::kMinObjectHeightCm, OpticsConfig::kMaxObjectHeightCm);

    if (state.objectDistanceCm != previousDistanceCm || state.focalLengthCm != previousFocalLengthCm ||
        state.desiredMagnification != previousDesiredMagnification) {
        state.focusFitMessage.clear();
    }

    if (mousePressed && CheckCollisionPointRec(mouse, layout.fitFocusButton)) {
        const auto fit = OpticsEngine::FitFocalLength(state.objectDistanceCm, state.desiredMagnification);
        state.focusFitSucceeded = fit.focalLengthCm.has_value();
        if (fit.focalLengthCm) {
            state.focalLengthCm = *fit.focalLengthCm;
            state.focusFitMessage = "Подобран фокус " + FormatFloat(state.focalLengthCm) + " см";
        } else {
            state.focusFitMessage = fit.errorMessage;
        }
    }
}

void SceneRenderer::DrawOpticalAxisAndMarkers(const InteractionState& state, const OpticsResult& result) const {
    const float width = static_cast<float>(SceneConfig::kWindowWidth);
    const float height = static_cast<float>(SceneConfig::kWindowHeight);

    const float gridStepPx = 5.0f * SceneConfig::kPixelsPerCm;
    for (float x = std::fmod(state.lensScreenX, gridStepPx); x < width; x += gridStepPx) {
        DrawLineEx(Vector2{x, 0.0f}, Vector2{x, height}, 1.0f, kColorGrid);
    }
    for (float y = std::fmod(SceneConfig::kOpticalAxisY, gridStepPx); y < height; y += gridStepPx) {
        DrawLineEx(Vector2{0.0f, y}, Vector2{width, y}, 1.0f, kColorGrid);
    }

    DrawLineEx(Vector2{0.0f, SceneConfig::kOpticalAxisY},
               Vector2{width, SceneConfig::kOpticalAxisY},
               2.0f,
               kColorAxis);

    for (int cm = -70; cm <= 70; cm += 5) {
        if (cm == 0) {
            continue;
        }
        const Vector2 p = ToScreen(Vec2d{static_cast<double>(cm), 0.0}, state.lensScreenX);
        if (p.x < 10.0f || p.x > width - 10.0f) {
            continue;
        }
        const float tickHalf = (cm % 10 == 0) ? 6.0f : 3.0f;
        DrawLineEx(Vector2{p.x, SceneConfig::kOpticalAxisY - tickHalf},
                   Vector2{p.x, SceneConfig::kOpticalAxisY + tickHalf},
                   1.5f,
                   kColorAxis);
    }

    const struct Marker {
        Vec2d pos;
        const char* label;
    } markers[] = {
        {result.frontFocusCm, "F"},
        {result.backFocusCm, "F'"},
        {result.frontDoubleFocusCm, "2F"},
        {result.backDoubleFocusCm, "2F'"},
    };

    for (const auto& m : markers) {
        const Vector2 sp = ToScreen(m.pos, state.lensScreenX);
        if (sp.x >= 0.0f && sp.x <= width) {
            DrawCircleV(sp, 5.5f, kColorFocusMarker);
            DrawTextRu(m.label, Vector2{sp.x - 8.0f, sp.y + 10.0f}, kFontSizeSmall, kColorFocusMarker);
        }
    }

    const Vector2 center = ToScreen(Vec2d{0.0, 0.0}, state.lensScreenX);
    DrawCircleV(center, 4.5f, kColorLensStroke);
    DrawTextRu("O", Vector2{center.x + 8.0f, center.y + 8.0f}, kFontSizeSmall, kColorLensStroke);
}

void SceneRenderer::DrawThinLens(float lensScreenX) const {
    const float topY = SceneConfig::kOpticalAxisY - SceneConfig::kLensHalfHeightPx;
    const float botY = SceneConfig::kOpticalAxisY + SceneConfig::kLensHalfHeightPx;
    const float halfW = SceneConfig::kLensHalfThicknessPx;

    DrawLineEx(Vector2{lensScreenX, topY}, Vector2{lensScreenX, botY}, 2.5f, kColorLensStroke);

    constexpr int kSegments = 28;
    for (int i = 0; i < kSegments; ++i) {
        const float t0 = static_cast<float>(i) / kSegments;
        const float t1 = static_cast<float>(i + 1) / kSegments;
        const float y0 = topY + t0 * (botY - topY);
        const float y1 = topY + t1 * (botY - topY);
        const float xOff0 = halfW * std::sin(t0 * 3.14159265f);
        const float xOff1 = halfW * std::sin(t1 * 3.14159265f);

        DrawLineEx(Vector2{lensScreenX - xOff0, y0}, Vector2{lensScreenX - xOff1, y1}, 2.0f, kColorLensFill);
        DrawLineEx(Vector2{lensScreenX + xOff0, y0}, Vector2{lensScreenX + xOff1, y1}, 2.0f, kColorLensFill);
    }

    DrawArrow(Vector2{lensScreenX, SceneConfig::kOpticalAxisY}, Vector2{lensScreenX, topY - 4.0f}, 2.5f, kColorLensStroke, false);
    DrawArrow(Vector2{lensScreenX, SceneConfig::kOpticalAxisY}, Vector2{lensScreenX, botY + 4.0f}, 2.5f, kColorLensStroke, false);
    DrawTextRu("Лупа (линза)", Vector2{lensScreenX - 46.0f, topY - 28.0f}, kFontSizeSmall, kColorLensStroke);
}

void SceneRenderer::DrawObjectAndCipher(const InteractionState& state, const OpticsResult& result) const {
    const Vector2 base = ToScreen(result.objectBaseCm, state.lensScreenX);
    const Vector2 tip = ToScreen(result.objectTipCm, state.lensScreenX);

    DrawArrow(base, tip, 4.0f, kColorObject, false);
    DrawTextRu("Предмет", Vector2{base.x - 28.0f, base.y + 10.0f}, kFontSizeSmall, kColorObject);

    const float objHeightPx = std::abs(base.y - tip.y);
    const float cardW = std::clamp(objHeightPx * 0.72f, 28.0f, 70.0f);
    const Rectangle card{base.x - cardW - 6.0f, tip.y, cardW, objHeightPx};
    DrawRectangleRec(card, Color{34, 58, 52, 220});
    DrawRectangleLinesEx(card, 1.5f, kColorObject);

    DrawTextRu("MFP-42", Vector2{card.x + 4.0f, card.y + card.height * 0.42f}, 9.0f, Color{155, 220, 190, 185});
}

void SceneRenderer::DrawImageAndCipher(const InteractionState& state, const OpticsResult& result) const {
    if (!result.hasFiniteImage) {
        const Rectangle banner{470.0f, 18.0f, 540.0f, 54.0f};
        DrawRectangleRec(banner, Color{58, 42, 16, 235});
        DrawRectangleLinesEx(banner, 2.0f, kColorWarning);
        DrawTextRu(result.statusMessage, Vector2{banner.x + 18.0f, banner.y + 16.0f}, kFontSizeMain, kColorWarning);
        return;
    }

    const Vector2 base = ToScreen(result.imageBaseCm, state.lensScreenX);
    const Vector2 tip = ToScreen(result.imageTipCm, state.lensScreenX);
    const bool isVirtual = (result.imageType == ImageType::Virtual);
    const Color imgColor = isVirtual ? kColorImageVirtual : kColorImageReal;

    if (base.x < -60.0f || base.x > static_cast<float>(SceneConfig::kWindowWidth) + 60.0f) {
        const std::string offscreenText = "Изображение за пределами экрана (d_i = " + FormatFloat(result.imageDistanceCm, 1) + " см)";
        DrawTextRu(offscreenText, Vector2{490.0f, 24.0f}, kFontSizeMain, imgColor);
    }

    DrawArrow(base, tip, 4.0f, imgColor, isVirtual);
    DrawTextRu(isVirtual ? "Мнимое изобр." : "Действ. изобр.",
               Vector2{base.x - 45.0f, isVirtual ? base.y + 12.0f : base.y - 24.0f},
               kFontSizeSmall,
               imgColor);

    const float imgHeightPx = std::abs(base.y - tip.y);
    const float absMag = static_cast<float>(std::abs(result.magnification));
    const float cardW = std::clamp(imgHeightPx * 0.72f, 18.0f, 190.0f);
    const float topY = std::min(base.y, tip.y);
    const float cardX = isVirtual ? (base.x - cardW - 6.0f) : (base.x + 8.0f);

    const Rectangle card{cardX, topY, cardW, std::max(imgHeightPx, 12.0f)};
    DrawRectangleRec(card, isVirtual ? Color{48, 36, 74, 190} : Color{68, 32, 42, 190});
    DrawRectangleLinesEx(card, isVirtual ? 1.5f : 2.0f, imgColor);

    const float cipherFontSize = std::clamp(9.0f * absMag, 8.0f, 34.0f);
    if (result.orientation == ImageOrientation::Upright) {
        const Color cipherColor = result.isCipherReadable ? kColorSuccess : imgColor;
        DrawTextRu("MFP-42", Vector2{card.x + 6.0f, card.y + card.height * 0.38f}, cipherFontSize, cipherColor);
    } else {
        const Vector2 center{card.x + card.width * 0.5f, card.y + card.height * 0.5f};
        const Vector2 txtSize = MeasureTextEx(uiFont_, "MFP-42", cipherFontSize, kFontSpacing);
        DrawTextPro(uiFont_,
                    "MFP-42",
                    center,
                    Vector2{txtSize.x * 0.5f, txtSize.y * 0.5f},
                    180.0f,
                    cipherFontSize,
                    kFontSpacing,
                    imgColor);
    }

    if (result.isCipherReadable) {
        const Rectangle badge{480.0f, 18.0f, 440.0f, 46.0f};
        DrawRectangleRec(badge, Color{18, 56, 38, 235});
        DrawRectangleLinesEx(badge, 2.0f, kColorSuccess);
        DrawTextRu("ШИФР РАСШИФРОВАН: MFP-42 (|M| >= 1.6x)",
                   Vector2{badge.x + 16.0f, badge.y + 13.0f},
                   kFontSizeMain,
                   kColorSuccess);
    }
}

void SceneRenderer::DrawCharacteristicRays(const InteractionState& state,
                                           const std::array<CharacteristicRay, 3>& rays) const {
    const std::array<Color, 3> rayColors{
        kColorRayParallel,
        kColorRayCenter,
        kColorRayFocus
    };

    for (std::size_t i = 0; i < rays.size(); ++i) {
        if (!rays[i].valid) {
            continue;
        }
        const Color c = rayColors[i];
        for (const auto& seg : rays[i].segments) {
            const Vector2 a = ToScreen(seg.start, state.lensScreenX);
            const Vector2 b = ToScreen(seg.end, state.lensScreenX);
            if (seg.isDashed) {
                DrawDashedLine(a, b, 2.0f, Color{c.r, c.g, c.b, 175});
            } else {
                DrawLineEx(a, b, 2.4f, c);
            }
        }
    }
}

void SceneRenderer::DrawTelemetryHud(const OpticsResult& result) const {
    const float pad = SceneConfig::kPanelPadding;
    const Rectangle panel{pad, pad, SceneConfig::kHudTopPanelWidth, SceneConfig::kHudTopPanelHeight};
    DrawRectangleRec(panel, kColorPanelBg);
    DrawRectangleLinesEx(panel, 1.5f, kColorPanelBorder);

    float y = panel.y + 12.0f;
    const float x = panel.x + 14.0f;
    DrawTextRu("Модель тонкой собирающей линзы", Vector2{x, y}, kFontSizeTitle, kColorAccent);
    y += 30.0f;

    DrawTextRu("1/f = 1/d_o + 1/d_i   |   M = -d_i / d_o", Vector2{x, y}, kFontSizeSmall, kColorTextMuted);
    y += 26.0f;

    DrawTextRu("Фокусное расстояние f: " + FormatFloat(result.focalLengthCm, 2) + " см", Vector2{x, y}, kFontSizeMain, kColorTextMain);
    y += 24.0f;
    DrawTextRu("Расстояние до предмета d_o: " + FormatFloat(result.objectDistanceCm, 2) + " см", Vector2{x, y}, kFontSizeMain, kColorTextMain);
    y += 24.0f;

    if (!result.hasFiniteImage) {
        DrawTextRu("Расстояние до изображения d_i: ∞ (в фокусе)", Vector2{x, y}, kFontSizeMain, kColorWarning);
        y += 24.0f;
        DrawTextRu("Линейное увеличение M: не определено", Vector2{x, y}, kFontSizeMain, kColorWarning);
    } else {
        DrawTextRu("Расстояние до изображения d_i: " + FormatFloat(result.imageDistanceCm, 2) + " см", Vector2{x, y}, kFontSizeMain, kColorTextMain);
        y += 24.0f;
        DrawTextRu("Увеличение M: " + FormatFloat(result.magnification, 2) + "x   (h_i = " + FormatFloat(result.imageHeightCm, 2) + " см)",
                   Vector2{x, y}, kFontSizeMain, kColorTextMain);
    }
    y += 24.0f;

    DrawTextRu("Тип: " + OpticsEngine::ToString(result.imageType), Vector2{x, y}, kFontSizeMain, kColorTextMain);
    y += 24.0f;
    DrawTextRu("Ориентация: " + OpticsEngine::ToString(result.orientation), Vector2{x, y}, kFontSizeMain, kColorTextMain);
}

void SceneRenderer::DrawRayLegend() const {
    const float pad = SceneConfig::kPanelPadding;
    const float w = 390.0f;
    const float h = 152.0f;
    const Rectangle panel{static_cast<float>(SceneConfig::kWindowWidth) - w - pad, pad, w, h};
    DrawRectangleRec(panel, kColorPanelBg);
    DrawRectangleLinesEx(panel, 1.5f, kColorPanelBorder);

    float y = panel.y + 12.0f;
    const float x = panel.x + 14.0f;
    DrawTextRu("3 характерных луча:", Vector2{x, y}, kFontSizeMain, kColorTextMain);
    y += 28.0f;

    DrawLineEx(Vector2{x, y + 8.0f}, Vector2{x + 28.0f, y + 8.0f}, 3.0f, kColorRayParallel);
    DrawTextRu("1. Параллельно оси -> через F'", Vector2{x + 36.0f, y}, kFontSizeSmall, kColorTextMain);
    y += 24.0f;

    DrawLineEx(Vector2{x, y + 8.0f}, Vector2{x + 28.0f, y + 8.0f}, 3.0f, kColorRayCenter);
    DrawTextRu("2. Через оптический центр O", Vector2{x + 36.0f, y}, kFontSizeSmall, kColorTextMain);
    y += 24.0f;

    DrawLineEx(Vector2{x, y + 8.0f}, Vector2{x + 28.0f, y + 8.0f}, 3.0f, kColorRayFocus);
    DrawTextRu("3. Через передний фокус F -> параллельно", Vector2{x + 36.0f, y}, kFontSizeSmall, kColorTextMain);
    y += 24.0f;

    DrawDashedLine(Vector2{x, y + 8.0f}, Vector2{x + 28.0f, y + 8.0f}, 2.0f, kColorImageVirtual);
    DrawTextRu("Пунктир: продолжение мнимых лучей", Vector2{x + 36.0f, y}, kFontSizeSmall, kColorTextMuted);
}

void SceneRenderer::DrawControlPanel(const InteractionState& state) const {
    const ControlLayout layout = ComputeControlLayout();
    DrawRectangleRec(layout.panel, kColorPanelBg);
    DrawRectangleLinesEx(layout.panel, 1.5f, kColorPanelBorder);

    DrawTextRu("Управление: мышь (перетащить предмет/лупу), A/D, W/S",
               Vector2{layout.panel.x + 14.0f, layout.panel.y + 10.0f},
               kFontSizeSmall,
               kColorTextMuted);

    auto drawSlider = [&](const Rectangle& track, const std::string& label, double val, double minV, double maxV,
                          const char* unit = "") {
        DrawTextRu(label + ": " + FormatFloat(val, 1) + unit,
                   Vector2{layout.panel.x + 14.0f, track.y - 3.0f},
                   kFontSizeSmall,
                   kColorTextMain);
        DrawRectangleRec(track, Color{48, 56, 74, 255});
        const float t = static_cast<float>((val - minV) / (maxV - minV));
        const Rectangle fill{track.x, track.y, track.width * t, track.height};
        DrawRectangleRec(fill, kColorAccent);
        DrawCircleV(Vector2{track.x + track.width * t, track.y + track.height * 0.5f}, 8.0f, kColorTextMain);
    };

    drawSlider(layout.sliderDistance, "d_o (см)", state.objectDistanceCm, OpticsConfig::kMinObjectDistanceCm, OpticsConfig::kMaxObjectDistanceCm);
    drawSlider(layout.sliderFocal, "f (см)", state.focalLengthCm, OpticsConfig::kMinFocalLengthCm, OpticsConfig::kMaxFocalLengthCm);
    drawSlider(layout.sliderHeight, "h_o (см)", state.objectHeightCm, OpticsConfig::kMinObjectHeightCm, OpticsConfig::kMaxObjectHeightCm);
    drawSlider(layout.sliderMagnification, "Желаемое увеличение", state.desiredMagnification,
               SceneConfig::kMinDesiredMagnification, SceneConfig::kMaxDesiredMagnification, "×");

    const std::array<const char*, 4> presetLabels{
        "1: d_o < f (Лупа)",
        "2: d_o = f (Фокус)",
        "3: f < d_o < 2f",
        "4: d_o > 2f"
    };

    const Vector2 mouse = GetMousePosition();
    for (std::size_t i = 0; i < layout.presetButtons.size(); ++i) {
        const bool hovered = CheckCollisionPointRec(mouse, layout.presetButtons[i]);
        DrawRectangleRec(layout.presetButtons[i], hovered ? Color{62, 86, 122, 255} : Color{40, 50, 68, 255});
        DrawRectangleLinesEx(layout.presetButtons[i], 1.0f, kColorPanelBorder);
        DrawTextRu(presetLabels[i],
                   Vector2{layout.presetButtons[i].x + 10.0f, layout.presetButtons[i].y + 7.0f},
                   kFontSizeSmall,
                   kColorTextMain);
    }

    const Rectangle fitButton = layout.fitFocusButton;
    const bool fitHover = CheckCollisionPointRec(mouse, fitButton);
    DrawRectangleRec(fitButton, fitHover ? Color{62, 86, 122, 255} : Color{40, 50, 68, 255});
    DrawRectangleLinesEx(fitButton, 1.0f, kColorAccent);
    DrawTextRu("Подобрать фокус", Vector2{fitButton.x + 10.0f, fitButton.y + 7.0f},
               kFontSizeSmall, kColorTextMain);
    if (!state.focusFitMessage.empty()) {
        DrawTextRu(state.focusFitMessage, Vector2{layout.panel.x + 14.0f, fitButton.y + fitButton.height + 5.0f},
                   kFontSizeSmall, state.focusFitSucceeded ? kColorSuccess : kColorWarning);
    }

    const bool exportHover = CheckCollisionPointRec(mouse, layout.exportButton);
    DrawRectangleRec(layout.exportButton, exportHover ? Color{54, 110, 82, 255} : Color{36, 76, 58, 255});
    DrawRectangleLinesEx(layout.exportButton, 1.5f, kColorSuccess);
    DrawTextRu("Отчёт TXT/CSV (R)",
               Vector2{layout.exportButton.x + 32.0f, layout.exportButton.y + 14.0f},
               kFontSizeMain,
               kColorTextMain);

    if (state.reportBannerTimerSec > 0.0) {
        DrawTextRu(state.reportJustExported ? "Сохранено: optics_report.txt и .csv" : "Ошибка записи отчёта",
                   Vector2{layout.exportButton.x - 45.0f, layout.exportButton.y - 24.0f},
                   kFontSizeSmall,
                   state.reportJustExported ? kColorSuccess : kColorImageReal);
    }
}

void SceneRenderer::Render(const InteractionState& state,
                           const OpticsResult& result,
                           const std::array<CharacteristicRay, 3>& rays) const {
    BeginDrawing();
    ClearBackground(kColorBackground);

    DrawOpticalAxisAndMarkers(state, result);
    DrawCharacteristicRays(state, rays);
    DrawThinLens(state.lensScreenX);
    DrawObjectAndCipher(state, result);
    DrawImageAndCipher(state, result);

    DrawTelemetryHud(result);
    DrawRayLegend();
    DrawControlPanel(state);

    EndDrawing();
}

}
