#include <sys/prctl.h>
#include <iostream>
#include "cli/Cli.hpp"
#include "core/Vault.hpp"
#include "crypto/Crypto.hpp"
#include "storage/SqliteStore.hpp"

int main(int argc, char** argv)
{
    try
    {
        prctl(PR_SET_DUMPABLE, 0); //no core dumps that contain secrets
        pv::crypto::init();
        pv::SqliteStore store(pv::defaultDbPath());
        pv::Vault vault(store);
        return pv::Cli(vault).run(argc, argv);
    }
    catch (const std::exception& e)
    {
        std::cerr << "fatal: " << e.what() << '\n';
        return 1;
    }
}