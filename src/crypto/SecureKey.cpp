#include "crypto/SecureKey.hpp"
#include <sodium.h>

namespace pv {
    SecureKey::SecureKey() : buf_{} { sodium_mlock(buf_.data(), size); }
    SecureKey::~SecureKey() { sodium_munlock(buf_.data(), size); }
}