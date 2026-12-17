#include "fireplace/terminal/PosixTerminalBackend.hpp"

#include <sys/ioctl.h>
#include <unistd.h>

namespace fireplace {

PosixTerminalBackend::~PosixTerminalBackend() {
    shutdown();
}

bool PosixTerminalBackend::initialize() {
    if (!isatty(STDIN_FILENO) || !isatty(STDOUT_FILENO)) {
        return false;
    }

    if (tcgetattr(STDIN_FILENO, &originalTermios_) != 0) {
        return false;
    }
    termiosSaved_ = true;

    termios raw = originalTermios_;
    raw.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;

    if (tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw) != 0) {
        shutdown();
        return false;
    }

    initialized_ = true;
    return true;
}

void PosixTerminalBackend::shutdown() noexcept {
    if (termiosSaved_) {
        tcsetattr(STDIN_FILENO, TCSAFLUSH, &originalTermios_);
        termiosSaved_ = false;
    }
    initialized_ = false;
}

TerminalSize PosixTerminalBackend::getSize() const {
    winsize window{};
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &window) == 0 &&
        window.ws_col > 0 && window.ws_row > 0) {
        return {static_cast<int>(window.ws_col), static_cast<int>(window.ws_row)};
    }
    return {};
}

bool PosixTerminalBackend::isInteractive() const {
    return initialized_;
}

void PosixTerminalBackend::write(const char* data, unsigned long size) {
    unsigned long written = 0;
    while (written < size) {
        const ssize_t result = ::write(STDOUT_FILENO, data + written, size - written);
        if (result <= 0) {
            break;
        }
        written += static_cast<unsigned long>(result);
    }
}

} // namespace fireplace
