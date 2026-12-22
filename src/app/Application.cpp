#include "fireplace/app/Application.hpp"
#include "fireplace/core/CpuLoadSampler.hpp"
#include "fireplace/fire/FireEngine.hpp"
#include "fireplace/render/AsciiRenderer.hpp"
#include "fireplace/render/FrameBuffer.hpp"
#include "fireplace/render/IRenderer.hpp"
#include "fireplace/render/PixelRenderer.hpp"
#include "fireplace/render/UnicodeRenderer.hpp"
#include "fireplace/terminal/PosixTerminalBackend.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include <thread>

#ifndef FIREPLACE_VERSION_STR
#error "FIREPLACE_VERSION_STR must be provided by CMake from VERSION"
#endif

namespace {
std::unique_ptr<fireplace::IRenderer> makeRenderer(const std::string& style) {
    if (style == "pixel") {
        return std::make_unique<fireplace::PixelRenderer>();
    }
    if (style == "unicode") {
        return std::make_unique<fireplace::UnicodeRenderer>();
    }
    return std::make_unique<fireplace::AsciiRenderer>();
}

std::string nextStyle(const std::string& current) {
    if (current == "realistic") {
        return "pixel";
    }
    if (current == "pixel") {
        return "unicode";
    }
    return "realistic";
}
} // namespace

namespace fireplace {

int Application::run(int argc, char** argv) {
    if (!parseArguments(argc, argv)) {
        return 2;
    }
    if (helpRequested_) {
        printHelp();
        return 0;
    }
    if (versionRequested_) {
        printVersion();
        return 0;
    }

    PosixTerminalBackend terminal;
    if (!terminal.initialize()) {
        std::cerr << terminal.errorMessage() << '\n';
        return 1;
    }

    const auto setFireSize = [](FireEngine& fire, TerminalSize size) {
        const int width = size.columns > 2 ? size.columns - 2 : 1;
        const int height = size.rows > 3 ? size.rows - 3 : 1;
        fire.resize(width, height);
    };

    FireEngine fire;
    setFireSize(fire, terminal.getSize());
    fire.setSparksEnabled(sparksEnabled_);
    // Establish the CPU load baseline before the interactive loop starts.
    cpuLoadSampler_.sample();

    FrameBuffer frameBuffer;
    frameBuffer.resize(fire.width(), fire.height());
    auto renderer = makeRenderer(style_);
    using Clock = std::chrono::steady_clock;
    const auto frameDuration = std::chrono::duration_cast<Clock::duration>(
        std::chrono::duration<double>(1.0 / static_cast<double>(fps_)));
    constexpr double simulationStep = 1.0 / 60.0;
    constexpr double maxFrameDelta = 0.25;
    constexpr auto cpuSampleInterval = std::chrono::milliseconds(500);
    double simulationAccumulator = 0.0;
    double cpuLoad = 0.0;
    const auto intensityFromLoad = [](double load) {
        return static_cast<float>(0.20 + 0.80 * std::clamp(load, 0.0, 1.0));
    };

    auto previous = Clock::now();
    auto nextFrame = previous;
    auto nextCpuSample = previous + cpuSampleInterval;
    bool running = true;

    while (running && !terminal.stopRequested()) {
        const auto now = Clock::now();
        if (cpuFlameHeightEnabled_ && now >= nextCpuSample) {
            if (const auto load = cpuLoadSampler_.sample()) {
                cpuLoad = *load;
                fire.setFlameIntensity(intensityFromLoad(cpuLoad));
            }
            nextCpuSample = now + cpuSampleInterval;
        }
        const double elapsed = std::chrono::duration<double>(now - previous).count();
        previous = now;
        simulationAccumulator += std::clamp(elapsed, 0.0, maxFrameDelta) * speed_;

        while (simulationAccumulator >= simulationStep) {
            fire.update(simulationStep);
            simulationAccumulator -= simulationStep;
        }

        for (const TerminalEvent& event : terminal.pollEvents()) {
            if (event.type == TerminalEventType::Key &&
                (event.key == 'q' || event.key == 'Q')) {
                running = false;
            } else if (event.type == TerminalEventType::Escape) {
                running = false;
            } else if (event.type == TerminalEventType::Key &&
                (event.key == 's' || event.key == 'S')) {
                style_ = nextStyle(style_);
                renderer = makeRenderer(style_);
                frameBuffer.invalidate();
                nextFrame = Clock::now();
            } else if (event.type == TerminalEventType::Key &&
                (event.key == 'h' || event.key == 'H')) {
                cpuFlameHeightEnabled_ = !cpuFlameHeightEnabled_;
                if (cpuFlameHeightEnabled_) {
                    fire.setFlameIntensity(intensityFromLoad(cpuLoad));
                    nextCpuSample = Clock::now();
                } else {
                    fire.setFlameIntensity(manualFlameIntensity_);
                }
            } else if (event.type == TerminalEventType::Key &&
                (event.key == 'v' || event.key == 'V')) {
                static constexpr float kLevels[] = {0.20f, 0.40f, 0.60f, 0.80f, 1.0f};
                constexpr int levelCount = static_cast<int>(sizeof(kLevels) / sizeof(kLevels[0]));
                int current = levelCount - 1;
                for (int i = 0; i < levelCount; ++i) {
                    if (manualFlameIntensity_ <= kLevels[i] + 0.01f) {
                        current = i;
                        break;
                    }
                }
                manualFlameIntensity_ = kLevels[(current + 1) % levelCount];
                cpuFlameHeightEnabled_ = false;
                fire.setFlameIntensity(manualFlameIntensity_);
            } else if (event.type == TerminalEventType::Resize) {
                setFireSize(fire, event.size);
                frameBuffer.resize(fire.width(), fire.height());
                constexpr char clearScreen[] = "\033[2J\033[H";
                terminal.write(clearScreen, sizeof(clearScreen) - 1);
                nextFrame = Clock::now();
            }
        }

        if (!terminal.errorMessage().empty()) {
            running = false;
        }

        const auto afterInput = Clock::now();
        if (running && afterInput >= nextFrame) {
            renderer->render(fire, frameBuffer);
            const std::string frame = frameBuffer.diff();
            if (!frame.empty() && !terminal.write(frame.data(), frame.size())) {
                running = false;
            }

            nextFrame += frameDuration;
            if (nextFrame <= afterInput) {
                nextFrame = afterInput + frameDuration;
            }
        } else if (running) {
            const auto untilFrame = nextFrame - afterInput;
            std::this_thread::sleep_for(
                std::min(untilFrame, std::chrono::duration_cast<Clock::duration>(
                    std::chrono::milliseconds(5))));
        }
    }

    terminal.shutdown();
    const std::string terminalError = terminal.errorMessage();
    if (!terminalError.empty()) {
        std::cerr << terminalError << '\n';
        return 1;
    }
    return 0;
}

bool Application::parseArguments(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];

        if (arg == "--help" || arg == "-h") {
            helpRequested_ = true;
            return true;
        }

        if (arg == "--version" || arg == "-V") {
            versionRequested_ = true;
            return true;
        }

        if (arg == "--style" || arg == "--fps" || arg == "--speed") {
            if (i + 1 >= argc) {
                std::cerr << "Missing value for " << arg << ".\n";
                return false;
            }

            const std::string value = argv[++i];
            if (arg == "--style") {
                if (value != "realistic" && value != "pixel" && value != "unicode") {
                    std::cerr << "Style must be realistic, pixel, or unicode.\n";
                    return false;
                }
                style_ = value;
            } else if (arg == "--fps") {
                try {
                    std::size_t parsed = 0;
                    const int fps = std::stoi(value, &parsed);
                    if (parsed != value.size() || fps < 1 || fps > 60) {
                        std::cerr << "FPS must be an integer between 1 and 60.\n";
                        return false;
                    }
                    fps_ = fps;
                } catch (...) {
                    std::cerr << "FPS must be an integer between 1 and 60.\n";
                    return false;
                }
            } else {
                try {
                    std::size_t parsed = 0;
                    const double speed = std::stod(value, &parsed);
                    if (parsed != value.size() || !std::isfinite(speed) ||
                        speed <= 0.0 || speed > 5.0) {
                        std::cerr << "Speed must be greater than 0 and at most 5.\n";
                        return false;
                    }
                    speed_ = speed;
                } catch (...) {
                    std::cerr << "Speed must be a number greater than 0 and at most 5.\n";
                    return false;
                }
            }
        } else if (arg == "--no-sparks") {
            sparksEnabled_ = false;
        } else {
            std::cerr << "Unknown argument: " << arg << '\n';
            return false;
        }
    }

    return true;
}

void Application::printHelp() const {
    std::cout
        << "Terminal Fireplace " << FIREPLACE_VERSION_STR << "\n"
        << "Usage: fireplace [options]\n\n"
        << "Options:\n"
        << "  --style NAME        Style: realistic, pixel, unicode\n"
        << "  --fps N             Rendering rate (1-60)\n"
        << "  --speed N           Simulation speed (0-5]\n"
        << "  --no-sparks         Disable sparks\n"
        << "  --version, -V       Show the version\n"
        << "  --help, -h          Show this help\n"
        << "\nControls:\n"
        << "  Q, Esc              Quit\n"
        << "  S                   Cycle render styles\n"
        << "  H                   Toggle CPU-driven flame height\n"
        << "  V                   Cycle flame intensity (standard mode)\n";
}

void Application::printVersion() const {
    std::cout << FIREPLACE_VERSION_STR << '\n';
}

} // namespace fireplace
