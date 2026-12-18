#pragma once

#include "fireplace/terminal/ITerminalBackend.hpp"

#include <chrono>
#include <signal.h>
#include <string>
#include <termios.h>
#include <vector>

namespace fireplace {

class PosixTerminalBackend final : public ITerminalBackend {
public:
    PosixTerminalBackend() = default;
    ~PosixTerminalBackend() override;

    bool initialize() override;
    void shutdown() noexcept override;
    TerminalSize getSize() const override;
    std::vector<TerminalEvent> pollEvents() override;
    bool isInteractive() const override;
    bool stopRequested() const noexcept override;
    bool write(const char* data, std::size_t size) override;
    const std::string& errorMessage() const noexcept override;

private:
    bool installSignalHandlers();
    void restoreSignalHandlers() noexcept;
    std::vector<TerminalEvent> parseBufferedInput(
        std::chrono::steady_clock::time_point now);

    termios originalTermios_{};
    struct sigaction oldSigintAction_{};
    struct sigaction oldSigtermAction_{};
    struct sigaction oldSigwinchAction_{};
    bool termiosSaved_ = false;
    bool sigintInstalled_ = false;
    bool sigtermInstalled_ = false;
    bool sigwinchInstalled_ = false;
    bool initialized_ = false;
    TerminalSize lastSize_{};
    std::string inputBuffer_;
    std::string error_;
    std::chrono::steady_clock::time_point escapeStartedAt_{};
    bool escapeTimerActive_ = false;
};

} // namespace fireplace
