#pragma once
#include <string>
#include "core/Vault.hpp"

namespace pv {
    class Cli
    {
        public:
            explicit Cli(Vault& vault) : vault_(vault) {}
            int run(int argc, char** argv);

        private:
            void cmdInit();
            void cmdAdd();
            void cmdList();
            void cmdGet(const std::string& idPrefix);
            void cmdDelete(const std::string& idPrefix);

            void unlockOrThrow();
            Entry findByPrefix(const std::string& prefic);
            static void usage();

            Vault& vault_;
    };
}