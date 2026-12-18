#include "fireplace/render/UnicodeRenderer.hpp"

#include "fireplace/render/FrameBuffer.hpp"
#include "RendererCommon.hpp"

#include <algorithm>
#include <cstddef>

namespace fireplace {

void UnicodeRenderer::render(const FireEngine& fire, FrameBuffer& buffer) const {
    static constexpr char32_t ramp[] = {U' ', U'░', U'▒', U'▓', U'█'};
    constexpr int rampSize = static_cast<int>(sizeof(ramp) / sizeof(ramp[0]));
    buffer.clear();

    const auto& field = fire.field();
    for (int y = 0; y < fire.height(); ++y) {
        for (int x = 0; x < fire.width(); ++x) {
            const auto index = static_cast<std::size_t>(y * fire.width() + x);
            const float value = std::clamp(field[index], 0.0f, 1.0f);
            const int rampIndex = std::clamp(
                static_cast<int>(value * static_cast<float>(rampSize)),
                0, rampSize - 1);
            const char32_t glyph = ramp[rampIndex];
            const int color = glyph == U' ' ? -1 : detail::heatColor(value);
            buffer.setCell(x, y, TerminalCell{glyph, color, -1, false});
        }
    }

    detail::renderEffects(fire, buffer, U'▓', U'█');
}

} // namespace fireplace
