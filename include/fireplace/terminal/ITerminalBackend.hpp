#pragma once

namespace fireplace {

struct TerminalSize {
    int columns = 80;
    int rows = 24;
};

class ITerminalBackend {
public:
    virtual ~ITerminalBackend() = default;

    virtual bool initialize() = 0;
    virtual void shutdown() noexcept = 0;
    virtual TerminalSize getSize() const = 0;
    virtual bool isInteractive() const = 0;
    virtual void write(const char* data, unsigned long size) = 0;
};

} // namespace fireplace
