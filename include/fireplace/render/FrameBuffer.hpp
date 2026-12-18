#pragma once

#include <string>
#include <vector>

namespace fireplace {

struct TerminalCell {
    char32_t glyph = U' ';
    int foreground = -1;
    int background = -1;
    bool bold = false;

    bool operator==(const TerminalCell&) const = default;
};

class FrameBuffer {
public:
    void resize(int width, int height);
    void clear();
    void invalidate() noexcept;
    void setCell(int x, int y, const TerminalCell& cell) noexcept;
    std::string diff();

    int width() const noexcept { return width_; }
    int height() const noexcept { return height_; }

private:
    int width_ = 0;
    int height_ = 0;
    bool frontValid_ = false;
    std::vector<TerminalCell> back_;
    std::vector<TerminalCell> front_;
};

} // namespace fireplace
