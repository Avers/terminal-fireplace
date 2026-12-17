#pragma once

#include "fireplace/fire/FireEngine.hpp"

#include <string>

namespace fireplace {

class AsciiRenderer {
public:
    std::string render(const FireEngine& fire) const;
};

} // namespace fireplace
