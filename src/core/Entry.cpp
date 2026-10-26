#include "core/Entry.hpp"
#include <cstdint>
#include <stdexcept>

namespace pv{
    namespace
    {
        void putField(Bytes& out, const std::string& s)
        {
            const auto n = static_cast<std::uint32_t>(s.size());
            for (int i = 0; i < 4; ++i)
                out.push_back(static_cast<unsigned char>((n >> (8 * i)) & 0xFF));
            out.insert(out.end(), s.begin(), s.end());
        }
    }

    std::string getField(const Bytes& in, std::size_t& pos)
    {
        if (in.size() - pos < 4)
            throw std::runtime_error("Corrupt Entry.");
        std::uint32_t n = 0;
        for (int i = 0; i < 4; ++i)
            n |= static_cast<std::uint32_t>(in[pos + i]) << (8 * i);
            pos += 4;
        if (n > in.size() - pos) throw std::runtime_error("Corrupt entry.");
        std::string s(reinterpret_cast<const char*>(in.data() + pos), n);
        pos += n;
        return s;
    }
}