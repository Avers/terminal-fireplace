#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace fireplace {

struct TerminalSize {
    int columns = 80;
    int rows = 24;

    bool operator==(const TerminalSize&) const = default;
};

enum class TerminalEventType {
    Key,
    EscapeSequence,
    Resize,
    Escape
};

struct TerminalEvent {
    TerminalEventType type = TerminalEventType::Key;
    char key = '\0';
    std::string sequence;
    TerminalSize size{};
};

class ITerminalBackend {
public:
    virtual ~ITerminalBackend() = default;

    virtual bool initialize() = 0;
    virtual void shutdown() noexcept = 0;
    virtual TerminalSize getSize() const = 0;
    virtual std::vector<TerminalEvent> pollEvents() = 0;
    virtual bool isInteractive() const = 0;
    virtual bool stopRequested() const noexcept = 0;
    virtual bool write(const char* data, std::size_t size) = 0;
    virtual const std::string& errorMessage() const noexcept = 0;
};

} // namespace fireplace
