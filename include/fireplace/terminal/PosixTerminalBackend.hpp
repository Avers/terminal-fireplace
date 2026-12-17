#pragma once

#include "fireplace/terminal/ITerminalBackend.hpp"

#include <termios.h>

namespace fireplace {

class PosixTerminalBackend final : public ITerminalBackend {
public:
    PosixTerminalBackend() = default;
    ~PosixTerminalBackend() override;

    bool initialize() override;
    void shutdown() noexcept override;
    TerminalSize getSize() const override;
    bool isInteractive() const override;
    void write(const char* data, unsigned long size) override;

private:
    termios originalTermios_{};
    bool termiosSaved_ = false;
    bool initialized_ = false;
};

} // namespace fireplace
