#include "fireplace/render/FrameBuffer.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>

namespace {
void appendNumber(std::string& output, int value) {
    output += std::to_string(value);
}

void appendUtf8(std::string& output, char32_t glyph) {
    const auto codepoint = static_cast<std::uint32_t>(glyph);
    if (codepoint <= 0x7f) {
        output.push_back(static_cast<char>(codepoint));
    } else if (codepoint <= 0x7ff) {
        output.push_back(static_cast<char>(0xc0 | (codepoint >> 6)));
        output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
    } else if (codepoint <= 0xffff && (codepoint < 0xd800 || codepoint > 0xdfff)) {
        output.push_back(static_cast<char>(0xe0 | (codepoint >> 12)));
        output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f)));
        output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
    } else if (codepoint <= 0x10ffff &&
        (codepoint < 0xd800 || codepoint > 0xdfff)) {
        output.push_back(static_cast<char>(0xf0 | (codepoint >> 18)));
        output.push_back(static_cast<char>(0x80 | ((codepoint >> 12) & 0x3f)));
        output.push_back(static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f)));
        output.push_back(static_cast<char>(0x80 | (codepoint & 0x3f)));
    } else {
        output.append("\xef\xbf\xbd");
    }
}

void appendStyle(std::string& output, const fireplace::TerminalCell& cell) {
    output.append("\033[0");
    if (cell.bold) {
        output.append(";1");
    }
    if (cell.foreground >= 0) {
        output.append(";38;5;");
        appendNumber(output, cell.foreground);
    } else {
        output.append(";39");
    }
    if (cell.background >= 0) {
        output.append(";48;5;");
        appendNumber(output, cell.background);
    } else {
        output.append(";49");
    }
    output.push_back('m');
}
} // namespace

namespace fireplace {

void FrameBuffer::resize(int width, int height) {
    width_ = std::max(1, width);
    height_ = std::max(1, height);
    const auto cellCount =
        static_cast<std::size_t>(width_) * static_cast<std::size_t>(height_);
    back_.assign(cellCount, TerminalCell{});
    front_.assign(cellCount, TerminalCell{});
    frontValid_ = false;
}

void FrameBuffer::clear() {
    std::fill(back_.begin(), back_.end(), TerminalCell{});
}

void FrameBuffer::invalidate() noexcept {
    frontValid_ = false;
}

void FrameBuffer::setCell(int x, int y, const TerminalCell& cell) noexcept {
    if (x < 0 || x >= width_ || y < 0 || y >= height_) {
        return;
    }
    const auto index =
        static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) +
        static_cast<std::size_t>(x);
    back_[index] = cell;
}

std::string FrameBuffer::diff() {
    std::string output;
    if (!frontValid_) {
        output.reserve(back_.size() * 4);
    }

    for (int y = 0; y < height_; ++y) {
        int x = 0;
        while (x < width_) {
            auto index =
                static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) +
                static_cast<std::size_t>(x);
            if (frontValid_ && back_[index] == front_[index]) {
                ++x;
                continue;
            }

            output.append("\033[");
            appendNumber(output, y + 1);
            output.push_back(';');
            appendNumber(output, x + 1);
            output.push_back('H');

            int previousForeground = std::numeric_limits<int>::min();
            int previousBackground = std::numeric_limits<int>::min();
            bool previousBold = false;

            while (x < width_) {
                index = static_cast<std::size_t>(y) * static_cast<std::size_t>(width_) +
                    static_cast<std::size_t>(x);
                if (frontValid_ && back_[index] == front_[index]) {
                    break;
                }

                const TerminalCell& cell = back_[index];
                if (cell.foreground != previousForeground ||
                    cell.background != previousBackground || cell.bold != previousBold) {
                    appendStyle(output, cell);
                    previousForeground = cell.foreground;
                    previousBackground = cell.background;
                    previousBold = cell.bold;
                }
                appendUtf8(output, cell.glyph);
                front_[index] = cell;
                ++x;
            }
            output.append("\033[0m");
        }
    }

    frontValid_ = true;
    return output;
}

} // namespace fireplace
