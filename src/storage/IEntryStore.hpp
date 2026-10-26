#pragma once
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "common/Types.hpp"

namespace pv {
    class IEntryStore
    {
        public:
            virtual ~IEntryStore() = default;

            virtual std::optional<Bytes> getMeta(const std::string& key) = 0;
            virtual void setMeta(const std::string& key, const Bytes& value) = 0;

            virtual void put(const std::string& id, const Bytes& blob) = 0;
            virtual std::optional<Bytes> get(const std::string& id) = 0;
            virtual std::vector<std::pair<std::string, Bytes>> all() = 0;
            virtual bool remove(const std::string& id) = 0;
    };
}