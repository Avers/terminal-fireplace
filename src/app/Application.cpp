#include "fireplace/app/Application.hpp"
#include "fireplace/fire/FireEngine.hpp"
#include "fireplace/render/AsciiRenderer.hpp"
#include "fireplace/terminal/PosixTerminalBackend.hpp"

#include <chrono>
#include <csignal>
#include <iostream>
#include <thread>

namespace {
volatile std::sig_atomic_t g_stopRequested = 0;

void handleSignal(int) {
    g_stopRequested = 1;
}
}

namespace fireplace {

int Application::run(int argc, char** argv) {
    if (!parseArguments(argc, argv)) {
        printHelp();
        return 0;
    }

    PosixTerminalBackend terminal;
    if (!terminal.initialize()) {
        std::cerr << "Unable to initialize an interactive terminal.\n";
        return 1;
    }

    std::signal(SIGINT, handleSignal);
    std::signal(SIGTERM, handleSignal);

    const TerminalSize size = terminal.getSize();
    const int width = size.columns > 2 ? size.columns - 2 : 1;
    const int height = size.rows > 3 ? size.rows - 3 : 1;

    FireEngine fire;
    fire.resize(width, height);

    AsciiRenderer renderer;
    const auto frameDuration = std::chrono::duration<double>(1.0 / fps_);
    auto previous = std::chrono::steady_clock::now();

    terminal.write("\033[?25l\033[2J", 10);

    while (!g_stopRequested) {
        const auto now = std::chrono::steady_clock::now();
        const double deltaTime = std::chrono::duration<double>(now - previous).count();
        previous = now;

        fire.update(deltaTime * speed_);
        const std::string frame = renderer.render(fire);
        terminal.write("\033[H", 3);
        terminal.write(frame.data(), static_cast<unsigned long>(frame.size()));

        std::this_thread::sleep_until(now + frameDuration);
    }

    terminal.write("\033[?25h\033[0m\n", 11);
    terminal.shutdown();
    return 0;
}

bool Application::parseArguments(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];

        if (arg == "--help" || arg == "-h") {
            return false;
        } else if (arg == "--style" && i + 1 < argc) {
            style_ = argv[++i];
            if (style_ != "realistic") {
                std::cerr << "Only the realistic style is implemented in this milestone.\n";
            }
        } else if (arg == "--fps" && i + 1 < argc) {
            fps_ = std::stoi(argv[++i]);
            if (fps_ < 1 || fps_ > 60) {
                std::cerr << "FPS must be between 1 and 60.\n";
                return false;
            }
        } else if (arg == "--speed" && i + 1 < argc) {
            speed_ = std::stod(argv[++i]);
            if (speed_ <= 0.0 || speed_ > 5.0) {
                std::cerr << "Speed must be greater than 0 and at most 5.\n";
                return false;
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
        << "Terminal Fireplace " << "0.1.0" << "\n"
        << "Usage: fireplace [options]\n\n"
        << "Options:\n"
        << "  --style realistic   Select rendering style\n"
        << "  --fps N             Rendering rate (1-60)\n"
        << "  --speed N           Simulation speed (0-5]\n"
        << "  --no-sparks         Disable sparks\n"
        << "  --help, -h          Show this help\n";
}

} // namespace fireplace
