#include "OpticsConfig.hpp"
#include "OpticsEngine.hpp"
#include "ReportGenerator.hpp"
#include "SceneRenderer.hpp"

#include <raylib.h>
#include <string>

#ifdef _WIN32
extern "C" __declspec(dllimport) int __stdcall SetConsoleOutputCP(unsigned int wCodePageID);
constexpr unsigned int kUtf8CodePage = 65001;
#endif

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(kUtf8CodePage);
#endif

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--report" || arg == "-r") {
            const bool ok = optics::ReportGenerator::ExportControlReport(
                "optics_report.txt", "optics_report.csv");
            return ok ? 0 : 1;
        }
    }

    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(optics::SceneConfig::kWindowWidth,
               optics::SceneConfig::kWindowHeight,
               "Оптическая линза: лупа для поиска скрытых деталей (МФП)");
    SetTargetFPS(optics::SceneConfig::kTargetFps);

    optics::SceneRenderer renderer;
    renderer.Init();

    optics::InteractionState state{};

    while (!WindowShouldClose()) {
        const double dt = static_cast<double>(GetFrameTime());
        renderer.HandleInput(state, dt);

        const optics::LensInput input{
            state.focalLengthCm,
            state.objectDistanceCm,
            state.objectHeightCm,
            optics::OpticsConfig::kFocusEpsilonCm
        };

        const optics::OpticsResult result = optics::OpticsEngine::Calculate(input);
        const auto rays = optics::OpticsEngine::BuildCharacteristicRays(result);

        renderer.Render(state, result, rays);
    }

    renderer.Shutdown();
    CloseWindow();
    return 0;
}
