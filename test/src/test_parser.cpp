#include "test_parser.hpp"

#include "garbage_collector.hpp"
#include "parser.hpp"
#include "template.hpp"
#include "value_node.hpp"

#include <cassert>
#include <iostream>
#include <string_view>

namespace TQDF::Test {

namespace {

const Data::Node* findField(const Data::Node* section, std::string_view key) {
    if (section == nullptr) {
        return nullptr;
    }
    for (const auto& field : section->fields()) {
        if (field.key == key) {
            return static_cast<const Data::Node*>(field.value_node);
        }
    }
    return nullptr;
}

void testTemplateDirectiveParsing() {
    {
        const auto res = Parse::ParseTemplate::parseDirective("@t title,", 1);
        assert(res.ok);
        assert(res.spec.has_value());
        assert(res.spec->name == "title");
        assert(res.spec->expectedType == "str");
        assert(!res.spec->hasValue);
    }
    {
        const auto res = Parse::ParseTemplate::parseDirective("@t int obj", 2);
        assert(res.ok);
        assert(res.spec.has_value());
        assert(res.spec->name == "obj");
        assert(res.spec->expectedType == "int");
        assert(!res.spec->hasValue);
    }
    {
        const auto res = Parse::ParseTemplate::parseDirective("@t float x:0.0", 3);
        assert(res.ok);
        assert(res.spec.has_value());
        assert(res.spec->name == "x");
        assert(res.spec->expectedType == "float");
        assert(res.spec->hasValue);
        assert(res.spec->rawValue == "0.0");
    }
}

void testValidDocumentAndCaseInsensitiveHeaders(Guard::GarbageCollector& gc, Parse::Parser& parser) {
    static constexpr std::string_view kDoc = R"TQD(
[title]
    # Comment Line
    #*
        Comment Lines
        "title:" equals "str title:".
        str is default value.
    *#
    @t title,
    @t int obj
[end]

[Title.subtitle]
    title: "subtitle0"
    int obj:0,
    @t float x:0.0
[end]

[title.subtitle.subsubtitle]
    title:"title content",
    int len:11,
    bool open:true,
    int obj:0,
    list list_data: [1,2,3],
    float x:1.0
[end]

[object]
    bool isObj:true
[end]

[object.one]
    int id:0,
    float x:0.0,
    title:"one"
[end]
)TQD";

    parser.reset();
    const auto result = parser.parseText(kDoc);

    assert(result.ok);
    assert(!result.error.has_value());
    assert(result.rootSection != nullptr);

    const auto& rules = parser.templateRulesBySection();
    assert(rules.find("title") != rules.end());
    assert(rules.at("title").size() == 2);

    std::size_t objectCount = 0;
    std::size_t titleCount = 0;
    for (const Data::Node* child : result.rootSection->children()) {
        const std::string path = parser.sectionPathOf(child);
        if (path == "object") {
            ++objectCount;
            const Data::Node* isObj = findField(child, "isObj");
            assert(isObj != nullptr);
            assert(isObj->kind() == Data::ValueKind::Bool);
            assert(isObj->as_bool() == true);
        } else if (path == "title") {
            ++titleCount;
            const Data::Node* titleField = findField(child, "title");
            const Data::Node* objField = findField(child, "obj");
            assert(titleField != nullptr && titleField->kind() == Data::ValueKind::Null);
            assert(objField != nullptr && objField->kind() == Data::ValueKind::Null);
        }
    }
    assert(objectCount == 1);
    assert(titleCount == 1);
    (void)gc;
}

void testInvalidBracketHeaderRejected(Parse::Parser& parser) {
    parser.reset();
    const auto result = parser.parseText("[broken.header\n[end]\n");

    assert(!result.ok);
    assert(result.error.has_value());
}

void testUnclosedBlockRejected(Parse::Parser& parser) {
    parser.reset();
    const auto result = parser.parseText("[title]\n    title: \"ok\"\n");

    assert(!result.ok);
    assert(result.error.has_value());
}

} // namespace

bool runParserTests(Guard::GarbageCollector& gc, Parse::Parser& parser, std::string_view assetDir) {
    (void)assetDir;
    testTemplateDirectiveParsing();
    testValidDocumentAndCaseInsensitiveHeaders(gc, parser);
    testInvalidBracketHeaderRejected(parser);
    testUnclosedBlockRejected(parser);
    parser.reset();

    std::cout << "[OK] test_parser passed\n";
    return true;
}

} 