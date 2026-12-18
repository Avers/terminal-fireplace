#include "fireplace/render/PixelRenderer.hpp"

#include "fireplace/render/FrameBuffer.hpp"
#include "RendererCommon.hpp"

#include <algorithm>
#include <cstddef>

namespace fireplace {

void PixelRenderer::render(const FireEngine& fire, FrameBuffer& buffer) const {
    static constexpr int pixelPalette[] = {52, 124, 160, 196, 202, 208, 214, 220, 226, 231};
    constexpr int paletteSize =
        static_cast<int>(sizeof(pixelPalette) / sizeof(pixelPalette[0]));
    buffer.clear();

    const auto& field = fire.field();
    for (int y = 0; y < fire.height(); ++y) {
        for (int x = 0; x < fire.width(); ++x) {
            const auto index = static_cast<std::size_t>(y * fire.width() + x);
            const float value = std::clamp(field[index], 0.0f, 1.0f);
            if (value < 0.1f) {
                continue;
            }

            const int colorIndex = std::clamp(
                static_cast<int>(value * static_cast<float>(paletteSize)),
                0, paletteSize - 1);
            buffer.setCell(
                x, y, TerminalCell{U'█', pixelPalette[colorIndex], -1, false});
        }
    }

    detail::renderEffects(fire, buffer, U'█', U'█');
}

} // namespace fireplace
