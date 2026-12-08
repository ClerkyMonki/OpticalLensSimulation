#include "OpticsEngine.hpp"

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>

using namespace optics;

#define OPTICS_CHECK(cond)                                                                         \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            std::cerr << "CHECK FAILED at line " << __LINE__ << ": " << #cond << std::endl;        \
            std::exit(1);                                                                          \
        }                                                                                          \
    } while (false)

namespace {

bool NearlyEqual(double a, double b, double tol = 1e-6) {
    return std::abs(a - b) <= tol;
}

void TestLoupeModeVirtualMagnified() {
    const LensInput in{15.0, 10.0, 4.0, 0.25};
    const OpticsResult res = OpticsEngine::Calculate(in);

    OPTICS_CHECK(res.hasFiniteImage);
    OPTICS_CHECK(res.regime == OpticsRegime::VirtualMagnified);
    OPTICS_CHECK(res.imageType == ImageType::Virtual);
    OPTICS_CHECK(res.orientation == ImageOrientation::Upright);
    OPTICS_CHECK(NearlyEqual(res.imageDistanceCm, -30.0));
    OPTICS_CHECK(NearlyEqual(res.magnification, 3.0));
    OPTICS_CHECK(NearlyEqual(res.imageHeightCm, 12.0));
    OPTICS_CHECK(res.isCipherReadable);
}

void TestAtFocusEdgeCase() {
    for (double d_o : {15.0, 15.1, 14.85}) {
        const LensInput in{15.0, d_o, 4.0, 0.25};
        const OpticsResult res = OpticsEngine::Calculate(in);

        OPTICS_CHECK(!res.hasFiniteImage);
        OPTICS_CHECK(res.regime == OpticsRegime::AtFocus);
        OPTICS_CHECK(res.imageType == ImageType::None);
        OPTICS_CHECK(res.orientation == ImageOrientation::None);
        OPTICS_CHECK(!std::isnan(res.imageDistanceCm) && !std::isinf(res.imageDistanceCm));
        OPTICS_CHECK(!std::isnan(res.magnification) && !std::isinf(res.magnification));
        OPTICS_CHECK(res.statusMessage.find("Изображение в бесконечности") != std::string::npos);
    }
}

void TestBetweenFAnd2F() {
    const LensInput in{15.0, 22.5, 4.0, 0.25};
    const OpticsResult res = OpticsEngine::Calculate(in);

    OPTICS_CHECK(res.hasFiniteImage);
    OPTICS_CHECK(res.regime == OpticsRegime::RealMagnified);
    OPTICS_CHECK(res.imageType == ImageType::Real);
    OPTICS_CHECK(res.orientation == ImageOrientation::Inverted);
    OPTICS_CHECK(NearlyEqual(res.imageDistanceCm, 45.0));
    OPTICS_CHECK(NearlyEqual(res.magnification, -2.0));
    OPTICS_CHECK(NearlyEqual(res.imageHeightCm, -8.0));
    OPTICS_CHECK(!res.isCipherReadable);
}

void TestAt2FEqualSize() {
    const LensInput in{15.0, 30.0, 4.0, 0.25};
    const OpticsResult res = OpticsEngine::Calculate(in);

    OPTICS_CHECK(res.hasFiniteImage);
    OPTICS_CHECK(res.regime == OpticsRegime::RealEqual);
    OPTICS_CHECK(res.imageType == ImageType::Real);
    OPTICS_CHECK(res.orientation == ImageOrientation::Inverted);
    OPTICS_CHECK(NearlyEqual(res.imageDistanceCm, 30.0));
    OPTICS_CHECK(NearlyEqual(res.magnification, -1.0));
}

void TestBeyond2FDiminished() {
    const LensInput in{15.0, 45.0, 4.0, 0.25};
    const OpticsResult res = OpticsEngine::Calculate(in);

    OPTICS_CHECK(res.hasFiniteImage);
    OPTICS_CHECK(res.regime == OpticsRegime::RealDiminished);
    OPTICS_CHECK(res.imageType == ImageType::Real);
    OPTICS_CHECK(res.orientation == ImageOrientation::Inverted);
    OPTICS_CHECK(NearlyEqual(res.imageDistanceCm, 22.5));
    OPTICS_CHECK(NearlyEqual(res.magnification, -0.5));
    OPTICS_CHECK(NearlyEqual(res.imageHeightCm, -2.0));
}

void TestCharacteristicRays() {
    {
        const OpticsResult res = OpticsEngine::Calculate(LensInput{15.0, 10.0, 4.0, 0.25});
        const auto rays = OpticsEngine::BuildCharacteristicRays(res);
        for (const auto& r : rays) {
            OPTICS_CHECK(r.valid);
            bool hasDashed = false;
            for (const auto& seg : r.segments) {
                if (seg.isDashed) {
                    hasDashed = true;
                }
            }
            OPTICS_CHECK(hasDashed);
        }
    }

    {
        const OpticsResult res = OpticsEngine::Calculate(LensInput{15.0, 15.0, 4.0, 0.25});
        const auto rays = OpticsEngine::BuildCharacteristicRays(res);
        OPTICS_CHECK(rays[0].valid && rays[1].valid && !rays[2].valid);

        const auto& out0 = rays[0].segments.back();
        const auto& out1 = rays[1].segments.back();
        const double slope0 = (out0.end.y - out0.start.y) / (out0.end.x - out0.start.x);
        const double slope1 = (out1.end.y - out1.start.y) / (out1.end.x - out1.start.x);
        OPTICS_CHECK(NearlyEqual(slope0, slope1, 1e-5));
    }
}

void TestInvalidInputs() {
    const OpticsResult r1 = OpticsEngine::Calculate(LensInput{-5.0, 10.0, 4.0, 0.25});
    OPTICS_CHECK(r1.regime == OpticsRegime::InvalidInput);
    OPTICS_CHECK(!r1.hasFiniteImage);

    const OpticsResult r2 = OpticsEngine::Calculate(LensInput{15.0, 0.0, 4.0, 0.25});
    OPTICS_CHECK(r2.regime == OpticsRegime::InvalidInput);
    OPTICS_CHECK(!r2.hasFiniteImage);
}

void TestControlCasesGeneration() {
    const auto cases = OpticsEngine::GenerateControlCases(15.0, 4.0);
    OPTICS_CHECK(cases.size() == 4);
    OPTICS_CHECK(cases[0].result.regime == OpticsRegime::VirtualMagnified);
    OPTICS_CHECK(cases[1].result.regime == OpticsRegime::AtFocus);
    OPTICS_CHECK(cases[2].result.regime == OpticsRegime::RealMagnified);
    OPTICS_CHECK(cases[3].result.regime == OpticsRegime::RealDiminished);
}

void TestFitFocalLength() {
    struct FitCase {
        double objectDistanceCm;
        double magnification;
        double focalLengthCm;
    };
    const FitCase cases[]{
        {10.0, 2.0, 20.0},
        {10.0, 3.0, 15.0},
        {10.0, 5.0, 12.5},
        {2.5, 2.0, OpticsConfig::kMinFocalLengthCm},
        {17.5, 2.0, OpticsConfig::kMaxFocalLengthCm},
        {5.0, 21.0, 5.0 + OpticsConfig::kFocusEpsilonCm},
    };

    for (const auto& test : cases) {
        const auto fit = OpticsEngine::FitFocalLength(test.objectDistanceCm, test.magnification);
        OPTICS_CHECK(fit.focalLengthCm.has_value());
        OPTICS_CHECK(fit.errorMessage.empty());
        OPTICS_CHECK(NearlyEqual(*fit.focalLengthCm, test.focalLengthCm));

        LensInput input{};
        input.objectDistanceCm = test.objectDistanceCm;
        input.focalLengthCm = *fit.focalLengthCm;
        const auto result = OpticsEngine::Calculate(input);
        OPTICS_CHECK(result.hasFiniteImage);
        OPTICS_CHECK(result.regime == OpticsRegime::VirtualMagnified);
        OPTICS_CHECK(result.imageType == ImageType::Virtual);
        OPTICS_CHECK(result.orientation == ImageOrientation::Upright);
        OPTICS_CHECK(NearlyEqual(result.magnification, test.magnification));
    }
}

void TestFitFocalLengthRejectsInvalidInputs() {
    const auto checkRejected = [](double objectDistanceCm, double magnification) {
        const auto fit = OpticsEngine::FitFocalLength(objectDistanceCm, magnification);
        OPTICS_CHECK(!fit.focalLengthCm.has_value());
        OPTICS_CHECK(!fit.errorMessage.empty());
    };

    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    for (const double invalidDistance : {0.0, -1.0, nan, inf, -inf}) {
        checkRejected(invalidDistance, 2.0);
    }
    for (const double invalidMagnification : {1.0, 0.5, 0.0, -2.0, nan, inf, -inf}) {
        checkRejected(10.0, invalidMagnification);
    }

    checkRejected(2.0, 2.0);
    checkRejected(10.0, 1.1);
    checkRejected(std::numeric_limits<double>::max(), 2.0);
    checkRejected(5.0, 22.0);
}

}

int main() {
    TestLoupeModeVirtualMagnified();
    TestAtFocusEdgeCase();
    TestBetweenFAnd2F();
    TestAt2FEqualSize();
    TestBeyond2FDiminished();
    TestCharacteristicRays();
    TestInvalidInputs();
    TestControlCasesGeneration();
    TestFitFocalLength();
    TestFitFocalLengthRejectsInvalidInputs();

    std::cout << "All OpticsEngine unit tests passed!" << std::endl;
    return 0;
}
