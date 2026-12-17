#pragma once

#include "garbage_collector.hpp"
#include "parser.hpp"

#include <string_view>

namespace TQDF::Test {

bool runTypeTests(
    TQDF::Guard::GarbageCollector& gc,
    TQDF::Parse::Parser& parser,
    std::string_view assetDir
);

} 