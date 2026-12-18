#include "fireplace/render/AsciiRenderer.hpp"

#include <algorithm>
#include <cstddef>

namespace fireplace {

std::string AsciiRenderer::render(const FireEngine& fire) const {
    static constexpr char ramp[] = " .:-=+*#%@";
    static constexpr const char* fireColors[] = {
        "\033[38;5;52m",  // deep red
        "\033[38;5;88m",
        "\033[38;5;124m",
        "\033[38;5;160m",
        "\033[38;5;196m",
        "\033[38;5;202m",
        "\033[38;5;208m", // orange
        "\033[38;5;214m",
        "\033[38;5;220m",
        "\033[38;5;226m", // bright yellow
        "\033[38;5;230m",
        "\033[38;5;231m"  // white-hot
    };
    static constexpr char resetColor[] = "\033[0m";
    constexpr int rampSize = static_cast<int>(sizeof(ramp) - 1);
    constexpr int colorCount = static_cast<int>(sizeof(fireColors) / sizeof(fireColors[0]));

    std::string output;
    output.reserve(static_cast<std::size_t>((fire.width() + 1) * fire.height()));

    const auto& field = fire.field();
    for (int y = 0; y < fire.height(); ++y) {
        int activeColor = -1;
        for (int x = 0; x < fire.width(); ++x) {
            const auto index = static_cast<std::size_t>(y * fire.width() + x);
            const float value = std::clamp(field[index], 0.0f, 1.0f);
            const int rampIndex = std::clamp(
                static_cast<int>(value * static_cast<float>(rampSize - 1)),
                0, rampSize - 1);
            const char glyph = ramp[rampIndex];

            if (glyph == ' ') {
                if (activeColor >= 0) {
                    output.append(resetColor, sizeof(resetColor) - 1);
                    activeColor = -1;
                }
            } else {
                const int colorIndex = std::clamp(
                    static_cast<int>(value * static_cast<float>(colorCount)),
                    0, colorCount - 1);
                if (colorIndex != activeColor) {
                    output.append(fireColors[colorIndex]);
                    activeColor = colorIndex;
                }
            }

            output.push_back(glyph);
        }

        if (activeColor >= 0) {
            output.append(resetColor, sizeof(resetColor) - 1);
        }
        output.push_back('\n');
    }

    return output;
}

} // namespace fireplace
