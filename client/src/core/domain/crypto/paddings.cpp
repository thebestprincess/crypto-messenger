#include "paddings.hpp"

#include <openssl/rand.h>

namespace client::domain::detail
{

auto fill_padding_random(std::span<std::byte> bytes) noexcept -> bool
{
    return RAND_bytes(reinterpret_cast<unsigned char*>(bytes.data()), static_cast<int>(bytes.size())) == 1;
}

} // namespace client::domain::detail
