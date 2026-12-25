#pragma once

#include "garbage_collector.hpp"
#include "parser.hpp"

#include <string_view>

namespace TQDF::Test {

bool runParserTests(Guard::GarbageCollector& gc, Parse::Parser& parser, std::string_view assetDir);

} 