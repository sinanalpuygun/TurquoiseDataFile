#pragma once

#include "garbage_collector.hpp"
#include "parser.hpp"

#include <string_view>

namespace TQDF::Test {

[[nodiscard]] bool runIoTests(
    TQDF::Guard::GarbageCollector& gc,
    TQDF::Parse::Parser& parser,
    std::string_view assetDir = "test/asset"
);

constexpr std::string_view sampleDocument = R"(
[meta]
    # Single line comment
    string title: "TQDF IO Test"
    int version: 2
    bool enabled: true

    #*
        Multi line block comment
        int ignored: 999
    *#
[end]

[meta.physics]
    float gravity: 9.81
    list samples: [1, 2.5, "tokat", true]
[end]

[meta.physics.position]
    float x: 9.81
    int y: 68
[end]
)";

} 