#include "cli/Terminal.hpp"
#include <termios.h>
#include <unistd.h>
#include <iostream>

namespace pv::term {
    std::string readLine(const std::string& prompt)
    {
        std::cerr << prompt << std::flush;
        std::string s;
        std::getline(std::cin, s);
        return s;
    }

    std::string readPassword(const std::string& prompt)
    {
        std::cerr << prompt << std::flush;
        termios oldt{};
        const bool tty = tcgetattr(STDIN_FILENO, &oldt) == 0;
        if (tty)
        {
            termios newt = oldt;
            newt.c_lflag &= ~static_cast<tcflag_t>(ECHO);
            tcsetattr(STDIN_FILENO, TCSAFLUSH, &newt);
        }
        std::string pw;
        std::getline(std::cin, pw);
        if (tty)
        {
            tcsetattr(STDIN_FILENO, TCSAFLUSH, &oldt);
            std::cerr << '\n';
        }
        return pw;
    }
}