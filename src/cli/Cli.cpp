#include "cli/Cli.hpp"
#include <iostream>
#include <stdexcept>
#include "cli/Terminal.hpp"

namespace pv {
    void Cli::usage()
    {
        std::cerr << "usage: passvault <command>\n"
                     "  init            create a new vault\n"
                     "  add             add a new entry\n"
                     "  list            list entries\n"
                     "  get <id>        show an antry (id or unique prefix)\n"
                     "  delete <id>     delete an entry\n";
    }

    int Cli::run(int argc, char** argv)
    {
        if (argc < 2)
        {
            usage();
            return 2;
        }
        const std::string cmd = argv[1];
        try
        {
            if (cmd == "init")
                cmdInit();
            else if (cmd == "add") 
                cmdAdd();
            else if (cmd == "list")
                cmdList();
            else if (cmd == "get" && argc == 3)
                cmdGet(argv[2]);
            else if (cmd == "delete" && argc == 3) 
                cmdDelete(argv[2]);
            else
            {
                usage();
                return 2;
            }
        }
        catch (const std::exception& e)
        {
            std::cerr << "error: " << e.what() << '\n';
            return 1;
        }
        return 0;
    }

    void Cli::unlockOrThrow()
    {
        if (!vault_.isInitialized())
            throw std::runtime_error("no vault found, run 'passvault init' first");
        if (!vault_.unlock(term::readPassword("Master password: ")))
            throw std::runtime_error("wrong master password.");
    }

    void Cli::cmdInit()
    {
        if (vault_.isInitialized())
            throw std::runtime_error("vault already initialized.");
        std::string a = term::readPassword("new master password: ");
        if (a.empty()) 
            throw std::runtime_error("password must not be empty");
        if (a != term::readPassword("Repeat password: ")) throw std::runtime_error("Passwords do not match.");
        vault_.init(a);
        std::cerr << "Vault created.\n";
    }

    void Cli::cmdAdd()
    {
        unlockOrThrow();
        Entry e;
        e.site = term::readLine("Site: ");
        e.username = term::readLine("Username: ");
        e.password = term::readLine("Password: ");
        e.notes = term::readLine("Notes: ");
        std::cout << vault_.add(std::move(e)).substr(0,8) << '\n';
    }

    void Cli::cmdList()
    {
        unlockOrThrow();
        for (const auto& e : vault_.list())
            std::cout << e.id.substr(0,8) << "  " << e.site << "  " << e.username << '\n';
    }

    Entry Cli::findByPrefix(const std::string& prefix)
    {
        if (prefix.empty()) 
            throw std::runtime_error("empty id");
        std::vector<Entry> hits;
        for (auto& e: vault_.list())
            if (e.id.rfind(prefix, 0) == 0) 
                hits.push_back(std::move(e));
        if (hits.empty())
            throw std::runtime_error("no entry matches '" + prefix + "'");
        if (hits.size() > 1) 
            throw std::runtime_error("id prefix is ambiguous");
        return std::move(hits.front());
    }

    void Cli::cmdGet(const std::string& prefix)
    {
        unlockOrThrow();
        Entry e = findByPrefix(prefix);
        std::cout << "site:     " << e.site << "\nUsername: " << e.username
                  << "\nPassword: " << e.password << "\nNotes:    " << e.notes << '\n'; 
    }

    void Cli::cmdDelete(const std::string& prefix)
    {
        unlockOrThrow();
        Entry e = findByPrefix(prefix);
        vault_.remove(e.id);
        std::cerr << "Deleted" << e.site << ".\n";
    }
}