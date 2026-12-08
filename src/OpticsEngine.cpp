#include "OpticsEngine.hpp"

#include <algorithm>
#include <cmath>

namespace optics {

namespace {

Vec2d ExtendAlongDirection(const Vec2d& origin, double dx, double dy, double lengthCm) {
    const double norm = std::hypot(dx, dy);
    if (norm <= 0.0) {
        return origin;
    }
    const double scale = lengthCm / norm;
    return Vec2d{origin.x + dx * scale, origin.y + dy * scale};
}

}

OpticsResult OpticsEngine::Calculate(const LensInput& input) {
    OpticsResult out{};
    out.focalLengthCm = input.focalLengthCm;
    out.objectDistanceCm = input.objectDistanceCm;
    out.objectHeightCm = input.objectHeightCm;

    if (input.focalLengthCm <= 0.0 || input.objectDistanceCm <= 0.0 || input.objectHeightCm <= 0.0 ||
        input.focusEpsilonCm <= 0.0) {
        out.regime = OpticsRegime::InvalidInput;
        out.imageType = ImageType::None;
        out.orientation = ImageOrientation::None;
        out.hasFiniteImage = false;
        out.statusMessage = "Некорректные параметры: f, d_o, h_o и ε должны быть > 0";
        return out;
    }

    const double f = input.focalLengthCm;
    const double d_o = input.objectDistanceCm;
    const double h_o = input.objectHeightCm;
    const double eps = input.focusEpsilonCm;

    out.objectBaseCm = Vec2d{-d_o, 0.0};
    out.objectTipCm = Vec2d{-d_o, h_o};
    out.frontFocusCm = Vec2d{-f, 0.0};
    out.backFocusCm = Vec2d{f, 0.0};
    out.frontDoubleFocusCm = Vec2d{-2.0 * f, 0.0};
    out.backDoubleFocusCm = Vec2d{2.0 * f, 0.0};

    if (std::abs(d_o - f) < eps) {
        out.regime = OpticsRegime::AtFocus;
        out.imageType = ImageType::None;
        out.orientation = ImageOrientation::None;
        out.hasFiniteImage = false;
        out.imageDistanceCm = 0.0;
        out.magnification = 0.0;
        out.imageHeightCm = 0.0;
        out.isCipherReadable = false;
        out.statusMessage = "Изображение в бесконечности (лучи идут параллельно)";
        return out;
    }

    const double d_i = (f * d_o) / (d_o - f);

    const double magnification = -d_i / d_o;
    const double h_i = magnification * h_o;

    out.hasFiniteImage = true;
    out.imageDistanceCm = d_i;
    out.magnification = magnification;
    out.imageHeightCm = h_i;
    out.imageBaseCm = Vec2d{d_i, 0.0};
    out.imageTipCm = Vec2d{d_i, h_i};

    if (d_o < f) {
        out.regime = OpticsRegime::VirtualMagnified;
        out.imageType = ImageType::Virtual;
        out.orientation = ImageOrientation::Upright;
        out.isCipherReadable = (magnification >= OpticsConfig::kLoupeReadabilityMinMagnification);
        out.statusMessage = out.isCipherReadable
                                ? "Режим лупы: шифр увеличен и читаем!"
                                : "Режим лупы: мнимое прямое увеличенное изображение";
    } else {
        out.imageType = ImageType::Real;
        out.orientation = ImageOrientation::Inverted;
        out.isCipherReadable = false;

        if (std::abs(d_o - 2.0 * f) <= eps) {
            out.regime = OpticsRegime::RealEqual;
            out.statusMessage = "Предмет в 2F: действительное перевёрнутое, |M| ≈ 1";
        } else if (d_o < 2.0 * f) {
            out.regime = OpticsRegime::RealMagnified;
            out.statusMessage = "Между F и 2F: действительное перевёрнутое увеличенное";
        } else {
            out.regime = OpticsRegime::RealDiminished;
            out.statusMessage = "За 2F: действительное перевёрнутое уменьшенное";
        }
    }

    return out;
}

FocalLengthFit OpticsEngine::FitFocalLength(double objectDistanceCm, double desiredMagnification) {
    if (!std::isfinite(objectDistanceCm) || objectDistanceCm <= 0.0) {
        return {std::nullopt, "Нужно конечное положительное расстояние до предмета."};
    }
    if (!std::isfinite(desiredMagnification) || desiredMagnification <= 1.0) {
        return {std::nullopt, "Нужно конечное увеличение больше 1×."};
    }

    const double focalLengthCm = objectDistanceCm * (desiredMagnification / (desiredMagnification - 1.0));
    if (!std::isfinite(focalLengthCm) || focalLengthCm < OpticsConfig::kMinFocalLengthCm ||
        focalLengthCm > OpticsConfig::kMaxFocalLengthCm) {
        return {std::nullopt, "Требуемый фокус вне доступного диапазона."};
    }
    if (focalLengthCm - objectDistanceCm < OpticsConfig::kFocusEpsilonCm) {
        return {std::nullopt, "Предмет слишком близко к переднему фокусу."};
    }

    return {focalLengthCm, {}};
}

std::array<CharacteristicRay, 3> OpticsEngine::BuildCharacteristicRays(
    const OpticsResult& result, double extensionLengthCm) {
    std::array<CharacteristicRay, 3> rays{};
    rays[0].kind = CharacteristicRayKind::ParallelToAxis;
    rays[1].kind = CharacteristicRayKind::ThroughOpticalCenter;
    rays[2].kind = CharacteristicRayKind::ThroughFrontFocus;

    if (result.regime == OpticsRegime::InvalidInput) {
        for (auto& r : rays) {
            r.valid = false;
        }
        return rays;
    }

    const Vec2d objTip = result.objectTipCm;
    const double f = result.focalLengthCm;
    const double d_o = result.objectDistanceCm;
    const double h_o = result.objectHeightCm;

    {
        const Vec2d lensHit{0.0, h_o};
        rays[0].segments.push_back(RaySegment{objTip, lensHit, false});

        const double dirX = f;
        const double dirY = -h_o;

        if (!result.hasFiniteImage) {
            const Vec2d farEnd = ExtendAlongDirection(lensHit, dirX, dirY, extensionLengthCm);
            rays[0].segments.push_back(RaySegment{lensHit, farEnd, false});
        } else if (result.imageType == ImageType::Real) {
            const double distToImage = std::hypot(result.imageTipCm.x - lensHit.x,
                                                  result.imageTipCm.y - lensHit.y);
            const double totalLen = std::max(distToImage + 12.0, extensionLengthCm * 0.5);
            const Vec2d farEnd = ExtendAlongDirection(lensHit, dirX, dirY, totalLen);
            rays[0].segments.push_back(RaySegment{lensHit, farEnd, false});
        } else {
            const Vec2d farEnd = ExtendAlongDirection(lensHit, dirX, dirY, extensionLengthCm);
            rays[0].segments.push_back(RaySegment{lensHit, farEnd, false});
            rays[0].segments.push_back(RaySegment{lensHit, result.imageTipCm, true});
        }
    }

    {
        const Vec2d opticalCenter{0.0, 0.0};
        rays[1].segments.push_back(RaySegment{objTip, opticalCenter, false});

        const double dirX = d_o;
        const double dirY = -h_o;

        if (!result.hasFiniteImage) {
            const Vec2d farEnd = ExtendAlongDirection(opticalCenter, dirX, dirY, extensionLengthCm);
            rays[1].segments.push_back(RaySegment{opticalCenter, farEnd, false});
        } else if (result.imageType == ImageType::Real) {
            const double distToImage = std::hypot(result.imageTipCm.x, result.imageTipCm.y);
            const double totalLen = std::max(distToImage + 12.0, extensionLengthCm * 0.5);
            const Vec2d farEnd = ExtendAlongDirection(opticalCenter, dirX, dirY, totalLen);
            rays[1].segments.push_back(RaySegment{opticalCenter, farEnd, false});
        } else {
            const Vec2d farEnd = ExtendAlongDirection(opticalCenter, dirX, dirY, extensionLengthCm);
            rays[1].segments.push_back(RaySegment{opticalCenter, farEnd, false});
            rays[1].segments.push_back(RaySegment{objTip, result.imageTipCm, true});
        }
    }

    {
        if (!result.hasFiniteImage) {
            rays[2].valid = false;
        } else if (result.imageType == ImageType::Real) {
            const Vec2d lensHit{0.0, result.imageHeightCm};
            rays[2].segments.push_back(RaySegment{objTip, lensHit, false});

            const double endX = std::max(result.imageTipCm.x + 12.0, extensionLengthCm * 0.5);
            rays[2].segments.push_back(RaySegment{lensHit, Vec2d{endX, lensHit.y}, false});
        } else {
            const Vec2d lensHit{0.0, result.imageHeightCm};
            rays[2].segments.push_back(RaySegment{result.frontFocusCm, objTip, true});
            rays[2].segments.push_back(RaySegment{objTip, lensHit, false});
            rays[2].segments.push_back(RaySegment{lensHit, Vec2d{extensionLengthCm, lensHit.y}, false});
            rays[2].segments.push_back(RaySegment{lensHit, result.imageTipCm, true});
        }
    }

    return rays;
}

std::vector<ControlCase> OpticsEngine::GenerateControlCases(
    double focalLengthCm, double objectHeightCm) {
    struct Spec {
        const char* name;
        const char* condition;
        double factor;
    };

    const std::array<Spec, 4> specs{{
        {"Режим лупы", "d_o < f", OpticsConfig::kPresetLoupeFactor},
        {"Предмет в фокусе", "d_o = f", OpticsConfig::kPresetAtFocusFactor},
        {"Проектор (между F и 2F)", "f < d_o < 2f", OpticsConfig::kPresetBetweenFAnd2FFactor},
        {"Уменьшенное (за 2F)", "d_o > 2f", OpticsConfig::kPresetBeyond2FFactor},
    }};

    std::vector<ControlCase> cases;
    cases.reserve(specs.size());

    for (const auto& spec : specs) {
        LensInput input{};
        input.focalLengthCm = focalLengthCm;
        input.objectDistanceCm = focalLengthCm * spec.factor;
        input.objectHeightCm = objectHeightCm;
        input.focusEpsilonCm = OpticsConfig::kFocusEpsilonCm;

        ControlCase c{};
        c.name = spec.name;
        c.condition = spec.condition;
        c.input = input;
        c.result = Calculate(input);
        cases.push_back(std::move(c));
    }

    return cases;
}

std::string OpticsEngine::ToString(ImageType type) {
    switch (type) {
        case ImageType::Real:
            return "Действительное";
        case ImageType::Virtual:
            return "Мнимое";
        case ImageType::None:
        default:
            return "Отсутствует (на бесконечности)";
    }
}

std::string OpticsEngine::ToString(ImageOrientation orientation) {
    switch (orientation) {
        case ImageOrientation::Upright:
            return "Прямое";
        case ImageOrientation::Inverted:
            return "Перевёрнутое";
        case ImageOrientation::None:
        default:
            return "Не определена";
    }
}

std::string OpticsEngine::ToString(OpticsRegime regime) {
    switch (regime) {
        case OpticsRegime::VirtualMagnified:
            return "Мнимое, прямое, увеличенное (лупа)";
        case OpticsRegime::AtFocus:
            return "В фокусе (в бесконечности)";
        case OpticsRegime::RealMagnified:
            return "Действительное, перевёрнутое, увеличенное";
        case OpticsRegime::RealEqual:
            return "Действительное, перевёрнутое, равное";
        case OpticsRegime::RealDiminished:
            return "Действительное, перевёрнутое, уменьшенное";
        case OpticsRegime::InvalidInput:
        default:
            return "Некорректный ввод";
    }
}

}
