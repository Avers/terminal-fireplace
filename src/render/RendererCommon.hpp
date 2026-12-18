#pragma once

#include "fireplace/fire/FireEngine.hpp"
#include "fireplace/render/FrameBuffer.hpp"

#include <algorithm>
#include <cstddef>

namespace fireplace::detail {

inline int heatColor(float value) noexcept {
    static constexpr int palette[] = {
        52, 88, 124, 160, 196, 202, 208, 214, 220, 226, 230, 231
    };
    constexpr int paletteSize = static_cast<int>(sizeof(palette) / sizeof(palette[0]));
    const int index = std::clamp(
        static_cast<int>(value * static_cast<float>(paletteSize)), 0, paletteSize - 1);
    return palette[index];
}

inline void renderEffects(
    const FireEngine& fire,
    FrameBuffer& buffer,
    char32_t emberGlyph,
    char32_t sparkGlyph) {
    if (fire.width() <= 0 || fire.height() <= 0) {
        return;
    }

    const auto& embers = fire.embers().intensities();
    const int emberY = fire.height() - 1;
    for (int x = 0; x < fire.width() && x < static_cast<int>(embers.size()); ++x) {
        if (embers[static_cast<std::size_t>(x)] >= 0.08f) {
            buffer.setCell(x, emberY, TerminalCell{emberGlyph, 208, -1, false});
        }
    }

    for (const SparkParticle& spark : fire.sparks().particles()) {
        if (spark.intensity <= 0.05f) {
            continue;
        }
        const int x = static_cast<int>(spark.x + 0.5f);
        const int y = static_cast<int>(spark.y + 0.5f);
        const int color = spark.intensity > 0.65f ? 226 : 214;
        buffer.setCell(x, y, TerminalCell{sparkGlyph, color, -1, true});
    }
}

} // namespace fireplace::detail
