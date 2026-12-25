# pragma once 
#include <string>

namespace TQDF::Parse::Model {
  struct TemplateFieldSpec {
    std::string name;
    std::string expectedType{"str"};
    bool hasValue{false};
    std::string_view rawValue{};
};
}
