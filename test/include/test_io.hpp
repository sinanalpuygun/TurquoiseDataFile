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
    string title: "TQDF IO Test",
    int version: 2,
    bool enabled: true,

    #*
        Multi line block comment
        int ignored: 999
    *#
    @t data,
    @t float x,
    @t int y:0,
    float z:0.0
[end]

[meta.physics]
    data:"01",
    float x:1.0,
    int y:2,
    float gravity: 9.81,
    list samples: [1, 2.5, "tokat", true]
[end]

[meta.physics.position]
    data:"02",
    float y:3.0,
    float x: 9.81,
    int y: 68
[end]
)";

} 