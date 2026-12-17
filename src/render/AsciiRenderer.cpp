#include "fireplace/render/AsciiRenderer.hpp"

#include <algorithm>

namespace fireplace {

std::string AsciiRenderer::render(const FireEngine& fire) const {
    static constexpr char ramp[] = " .:-=+*#%@";
    constexpr int rampSize = static_cast<int>(sizeof(ramp) - 1);

    std::string output;
    output.reserve(static_cast<std::size_t>((fire.width() + 1) * fire.height()));

    const auto& field = fire.field();
    for (int y = 0; y < fire.height(); ++y) {
        for (int x = 0; x < fire.width(); ++x) {
            const auto index = static_cast<std::size_t>(y * fire.width() + x);
            const float value = std::clamp(field[index], 0.0f, 1.0f);
            const int rampIndex = std::clamp(
                static_cast<int>(value * static_cast<float>(rampSize - 1)),
                0, rampSize - 1);
            output.push_back(ramp[rampIndex]);
        }
        output.push_back('\n');
    }

    return output;
}

} // namespace fireplace
