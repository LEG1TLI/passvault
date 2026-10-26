#pragma once
#include <string>
#include "common/Types.hpp"

namespace pv
{
    struct Entry
    {
        std::string id;
        std::string site, username, password, notes;
    };

    Bytes serialize(const Entry& e);
    Entry deserialize(const Bytes& data);
}