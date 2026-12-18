#include "fireplace/app/Application.hpp"
#include "fireplace/fire/FireEngine.hpp"
#include "fireplace/render/AsciiRenderer.hpp"
#include "fireplace/terminal/PosixTerminalBackend.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <string>
#include <thread>

namespace fireplace {

int Application::run(int argc, char** argv) {
    if (!parseArguments(argc, argv)) {
        return 2;
    }
    if (helpRequested_) {
        printHelp();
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

    AsciiRenderer renderer;
    using Clock = std::chrono::steady_clock;
    const auto frameDuration = std::chrono::duration_cast<Clock::duration>(
        std::chrono::duration<double>(1.0 / static_cast<double>(fps_)));
    constexpr double simulationStep = 1.0 / 60.0;
    constexpr double maxFrameDelta = 0.25;
    double simulationAccumulator = 0.0;

    auto previous = Clock::now();
    auto nextFrame = previous;
    bool running = true;

    while (running && !terminal.stopRequested()) {
        const auto now = Clock::now();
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
            } else if (event.type == TerminalEventType::Resize) {
                setFireSize(fire, event.size);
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
            const std::string frame = renderer.render(fire);
            constexpr char home[] = "\033[H";
            if (!terminal.write(home, sizeof(home) - 1) ||
                !terminal.write(frame.data(), frame.size())) {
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

    const std::string terminalError = terminal.errorMessage();
    terminal.shutdown();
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

        if (arg == "--style" || arg == "--fps" || arg == "--speed") {
            if (i + 1 >= argc) {
                std::cerr << "Missing value for " << arg << ".\n";
                return false;
            }

            const std::string value = argv[++i];
            if (arg == "--style") {
                if (value != "realistic") {
                    std::cerr << "Only the realistic style is implemented currently.\n";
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
        << "Terminal Fireplace 0.1.0\n"
        << "Usage: fireplace [options]\n\n"
        << "Options:\n"
        << "  --style realistic   Select rendering style\n"
        << "  --fps N             Rendering rate (1-60)\n"
        << "  --speed N           Simulation speed (0-5]\n"
        << "  --no-sparks         Disable sparks\n"
        << "  --help, -h          Show this help\n";
}

} // namespace fireplace
