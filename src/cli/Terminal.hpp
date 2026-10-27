#pragma once
#include <string>

namespace pv::term {
    std::string readLine(const std::string& prompt);
    std::string readPassword(const std::string& prompt);
}