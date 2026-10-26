#pragma once
#include <array>
#include <cstddef>

namespace pv {
    //key material to be locked in RAM and zeroed on destruction
class SecureKey{
    public:
        static constexpr std::size_t size = 32;
        SecureKey();
        ~SecureKey();
        SecureKey(const SecureKey&) = delete;
        SecureKey& operator=(const SecureKey&) = delete;

        unsigned char* data() {return buf_.data(); }
        const unsigned char* data() const { return buf_.data(); }
        
    private:
        std::array<unsigned char, size> buf_;
};
}