# pragma  once

# include "parse_mdl_headerkind.hpp"
# include <string>
# include <vector>

namespace TQDF::Parse::Model {
    struct SubHeaderResult {
        HeaderKind kind{HeaderKind::Invalid};
        std::string fullPath{};             
        std::vector<std::string> segments{}; 
    };
}