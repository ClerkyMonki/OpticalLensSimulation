#pragma once

#include "OpticsConfig.hpp"

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace optics {

struct Vec2d {
    double x = 0.0;
    double y = 0.0;
};

struct RaySegment {
    Vec2d start{};
    Vec2d end{};
    bool isDashed = false;
};

enum class ImageType {
    None,
    Real,
    Virtual
};

enum class ImageOrientation {
    None,
    Upright,
    Inverted
};

enum class OpticsRegime {
    InvalidInput,
    VirtualMagnified,
    AtFocus,
    RealMagnified,
    RealEqual,
    RealDiminished
};

struct LensInput {
    double focalLengthCm = OpticsConfig::kDefaultFocalLengthCm;
    double objectDistanceCm = OpticsConfig::kDefaultObjectDistanceCm;
    double objectHeightCm = OpticsConfig::kDefaultObjectHeightCm;
    double focusEpsilonCm = OpticsConfig::kFocusEpsilonCm;
};

struct OpticsResult {
    OpticsRegime regime = OpticsRegime::InvalidInput;
    ImageType imageType = ImageType::None;
    ImageOrientation orientation = ImageOrientation::None;

    bool hasFiniteImage = false;
    bool isCipherReadable = false;

    double focalLengthCm = 0.0;
    double objectDistanceCm = 0.0;
    double objectHeightCm = 0.0;

    double imageDistanceCm = 0.0;
    double magnification = 0.0;
    double imageHeightCm = 0.0;

    Vec2d objectBaseCm{};
    Vec2d objectTipCm{};
    Vec2d imageBaseCm{};
    Vec2d imageTipCm{};

    Vec2d frontFocusCm{};
    Vec2d backFocusCm{};
    Vec2d frontDoubleFocusCm{};
    Vec2d backDoubleFocusCm{};

    std::string statusMessage;
};

enum class CharacteristicRayKind {
    ParallelToAxis,
    ThroughOpticalCenter,
    ThroughFrontFocus
};

struct CharacteristicRay {
    CharacteristicRayKind kind = CharacteristicRayKind::ParallelToAxis;
    bool valid = true;
    std::vector<RaySegment> segments;
};

struct ControlCase {
    std::string name;
    std::string condition;
    LensInput input;
    OpticsResult result;
};

struct FocalLengthFit {
    std::optional<double> focalLengthCm;
    std::string errorMessage;
};

class OpticsEngine {
public:
    [[nodiscard]] static OpticsResult Calculate(const LensInput& input);

    [[nodiscard]] static FocalLengthFit FitFocalLength(
        double objectDistanceCm, double desiredMagnification);

    [[nodiscard]] static std::array<CharacteristicRay, 3> BuildCharacteristicRays(
        const OpticsResult& result,
        double extensionLengthCm = OpticsConfig::kRayExtensionLengthCm);

    [[nodiscard]] static std::vector<ControlCase> GenerateControlCases(
        double focalLengthCm = OpticsConfig::kDefaultFocalLengthCm,
        double objectHeightCm = OpticsConfig::kDefaultObjectHeightCm);

    [[nodiscard]] static std::string ToString(ImageType type);

    [[nodiscard]] static std::string ToString(ImageOrientation orientation);

    [[nodiscard]] static std::string ToString(OpticsRegime regime);
};

}
