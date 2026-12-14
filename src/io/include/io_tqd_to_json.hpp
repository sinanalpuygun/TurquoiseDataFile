#pragma once

#include "io_writer.hpp"
#include <string>

namespace TQDF::IO {
struct SectionFields;
[[nodiscard]] std::string tqdfToJson(const DocumentMap& sections, int indentWidth = 2);

} 