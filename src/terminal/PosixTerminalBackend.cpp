#include "fireplace/terminal/PosixTerminalBackend.hpp"

#include <cerrno>
#include <cstring>
#include <sys/ioctl.h>
#include <utility>
#include <unistd.h>

namespace {
volatile sig_atomic_t g_stopRequested = 0;
volatile sig_atomic_t g_resizeRequested = 0;

void handleTerminalSignal(int signalNumber) {
    if (signalNumber == SIGWINCH) {
        g_resizeRequested = 1;
    } else {
        g_stopRequested = 1;
    }
}

std::string systemError(const char* operation) {
    return std::string(operation) + ": " + std::strerror(errno);
}

void recordSystemError(std::string& destination, const char* operation) noexcept {
    if (!destination.empty()) {
        return;
    }
    try {
        destination = systemError(operation);
    } catch (...) {
        // Error reporting must not prevent terminal cleanup.
    }
}
} // namespace

namespace fireplace {

PosixTerminalBackend::~PosixTerminalBackend() {
    shutdown();
}

bool PosixTerminalBackend::initialize() {
    if (initialized_) {
        return true;
    }

    error_.clear();
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {
        error_ = "Interactive mode requires stdin and stdout to be terminals (TTYs).";
        return false;
    }

    if (tcgetattr(STDIN_FILENO, &originalTermios_) != 0) {
        error_ = systemError("Unable to read terminal settings");
        return false;
    }
    termiosSaved_ = true;

    termios raw = originalTermios_;
    raw.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) != 0) {
        error_ = systemError("Unable to configure terminal input");
        shutdown();
        return false;
    }

    g_stopRequested = 0;
    g_resizeRequested = 0;
    if (!installSignalHandlers()) {
        shutdown();
        return false;
    }

    initialized_ = true;
    lastSize_ = getSize();

    constexpr char enterTerminalMode[] = "\033[0m\033[?25l\033[2J\033[H";
    if (!write(enterTerminalMode, sizeof(enterTerminalMode) - 1)) {
        shutdown();
        return false;
    }

    return true;
}

void PosixTerminalBackend::shutdown() noexcept {
    if (initialized_) {
        constexpr char leaveTerminalMode[] = "\033[0m\033[?25h\n";
        try {
            write(leaveTerminalMode, sizeof(leaveTerminalMode) - 1);
        } catch (...) {
            // Terminal restoration below must still run if output fails.
        }
    }

    if (termiosSaved_) {
        if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &originalTermios_) == 0) {
            termiosSaved_ = false;
        } else {
            recordSystemError(error_, "Unable to restore terminal settings");
        }
    }

    restoreSignalHandlers();
    initialized_ = false;
    inputBuffer_.clear();
    escapeTimerActive_ = false;
}

TerminalSize PosixTerminalBackend::getSize() const {
    winsize window{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &window) == 0 &&
        window.ws_col > 0 && window.ws_row > 0) {
        return {static_cast<int>(window.ws_col), static_cast<int>(window.ws_row)};
    }

    if (lastSize_.columns > 0 && lastSize_.rows > 0) {
        return lastSize_;
    }
    return {};
}

std::vector<TerminalEvent> PosixTerminalBackend::pollEvents() {
    std::vector<TerminalEvent> events;
    if (!initialized_) {
        return events;
    }

    auto parsed = parseBufferedInput(std::chrono::steady_clock::now());
    events.insert(events.end(), parsed.begin(), parsed.end());

    char buffer[256];
    for (;;) {
        const ssize_t count = ::read(STDIN_FILENO, buffer, sizeof(buffer));
        if (count > 0) {
            inputBuffer_.append(buffer, static_cast<std::size_t>(count));
            parsed = parseBufferedInput(std::chrono::steady_clock::now());
            events.insert(events.end(), parsed.begin(), parsed.end());
            continue;
        }
        if (count == 0) {
            break;
        }
        if (errno == EINTR) {
            continue;
        }
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            break;
        }

        error_ = systemError("Unable to read terminal input");
        break;
    }

    parsed = parseBufferedInput(std::chrono::steady_clock::now());
    events.insert(events.end(), parsed.begin(), parsed.end());

    if (g_resizeRequested != 0) {
        g_resizeRequested = 0;
        const TerminalSize size = getSize();
        if (size != lastSize_) {
            lastSize_ = size;
            TerminalEvent event;
            event.type = TerminalEventType::Resize;
            event.size = size;
            events.push_back(event);
        }
    }

    return events;
}

bool PosixTerminalBackend::isInteractive() const {
    return initialized_;
}

bool PosixTerminalBackend::stopRequested() const noexcept {
    return g_stopRequested != 0;
}

bool PosixTerminalBackend::write(const char* data, std::size_t size) {
    std::size_t written = 0;
    while (written < size) {
        const ssize_t result = ::write(STDOUT_FILENO, data + written, size - written);
        if (result > 0) {
            written += static_cast<std::size_t>(result);
            continue;
        }
        if (result < 0 && errno == EINTR) {
            continue;
        }

        error_ = result == 0
            ? "Unable to write terminal output: write returned zero."
            : systemError("Unable to write terminal output");
        return false;
    }
    return true;
}

const std::string& PosixTerminalBackend::errorMessage() const noexcept {
    return error_;
}

bool PosixTerminalBackend::installSignalHandlers() {
    struct sigaction action{};
    action.sa_handler = handleTerminalSignal;
    sigemptyset(&action.sa_mask);
    action.sa_flags = 0;

    if (sigaction(SIGINT, &action, &oldSigintAction_) != 0) {
        error_ = systemError("Unable to install SIGINT handler");
        return false;
    }
    sigintInstalled_ = true;

    if (sigaction(SIGTERM, &action, &oldSigtermAction_) != 0) {
        error_ = systemError("Unable to install SIGTERM handler");
        restoreSignalHandlers();
        return false;
    }
    sigtermInstalled_ = true;

    if (sigaction(SIGWINCH, &action, &oldSigwinchAction_) != 0) {
        error_ = systemError("Unable to install SIGWINCH handler");
        restoreSignalHandlers();
        return false;
    }
    sigwinchInstalled_ = true;
    return true;
}

void PosixTerminalBackend::restoreSignalHandlers() noexcept {
    if (sigwinchInstalled_) {
        if (sigaction(SIGWINCH, &oldSigwinchAction_, nullptr) == 0) {
            sigwinchInstalled_ = false;
        } else {
            recordSystemError(error_, "Unable to restore SIGWINCH handler");
        }
    }
    if (sigtermInstalled_) {
        if (sigaction(SIGTERM, &oldSigtermAction_, nullptr) == 0) {
            sigtermInstalled_ = false;
        } else {
            recordSystemError(error_, "Unable to restore SIGTERM handler");
        }
    }
    if (sigintInstalled_) {
        if (sigaction(SIGINT, &oldSigintAction_, nullptr) == 0) {
            sigintInstalled_ = false;
        } else {
            recordSystemError(error_, "Unable to restore SIGINT handler");
        }
    }
}

std::vector<TerminalEvent> PosixTerminalBackend::parseBufferedInput(
    std::chrono::steady_clock::time_point now) {
    std::vector<TerminalEvent> events;

    while (!inputBuffer_.empty()) {
        if (inputBuffer_.front() != '\033') {
            TerminalEvent event;
            event.type = TerminalEventType::Key;
            event.key = inputBuffer_.front();
            events.push_back(event);
            inputBuffer_.erase(0, 1);
            escapeTimerActive_ = false;
            continue;
        }

        if (!escapeTimerActive_) {
            escapeStartedAt_ = now;
            escapeTimerActive_ = true;
        }

        if (inputBuffer_.size() == 1) {
            if (now - escapeStartedAt_ >= std::chrono::milliseconds(35)) {
                TerminalEvent event;
                event.type = TerminalEventType::Escape;
                events.push_back(event);
                inputBuffer_.erase(0, 1);
                escapeTimerActive_ = false;
                continue;
            }
            break;
        }

        if (inputBuffer_[1] == '\033') {
            TerminalEvent event;
            event.type = TerminalEventType::Escape;
            events.push_back(event);
            inputBuffer_.erase(0, 1);
            escapeTimerActive_ = false;
            continue;
        }

        if (inputBuffer_[1] == '[' || inputBuffer_[1] == 'O') {
            std::size_t sequenceEnd = std::string::npos;
            for (std::size_t index = 2; index < inputBuffer_.size(); ++index) {
                const unsigned char value =
                    static_cast<unsigned char>(inputBuffer_[index]);
                if (value >= 0x40 && value <= 0x7e) {
                    sequenceEnd = index;
                    break;
                }
            }

            if (sequenceEnd != std::string::npos) {
                TerminalEvent event;
                event.type = TerminalEventType::EscapeSequence;
                event.sequence = inputBuffer_.substr(0, sequenceEnd + 1);
                events.push_back(std::move(event));
                inputBuffer_.erase(0, sequenceEnd + 1);
                escapeTimerActive_ = false;
                continue;
            }

            if (inputBuffer_.size() >= 64 ||
                now - escapeStartedAt_ >= std::chrono::milliseconds(150)) {
                TerminalEvent event;
                event.type = TerminalEventType::EscapeSequence;
                event.sequence = inputBuffer_;
                events.push_back(std::move(event));
                inputBuffer_.clear();
                escapeTimerActive_ = false;
                continue;
            }
            break;
        }

        TerminalEvent event;
        event.type = TerminalEventType::EscapeSequence;
        event.sequence = inputBuffer_.substr(0, 2);
        events.push_back(std::move(event));
        inputBuffer_.erase(0, 2);
        escapeTimerActive_ = false;
    }

    return events;
}

} // namespace fireplace
