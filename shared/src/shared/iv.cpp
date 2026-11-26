#include "iv.hpp"

#include <sys/random.h>
#include <unistd.h>
#include <cerrno>

namespace shd
{

bool InitializationVector::fill_csprng(std::span<std::byte> out) noexcept
{
#if defined(__linux__)
    std::size_t offset { 0UZ };
    while (offset < out.size())
    {
        const ssize_t rc { ::getrandom(out.data() + offset, out.size() - offset, 0) };
        if (rc < 0)
        {
            if (errno == EINTR) continue;
            return false;
        }
        offset += static_cast<std::size_t>(rc);
    }
    return true;
#else
    // OpenSSL RAND_bytes
    (void)out;
    return false;
#endif
}

auto InitializationVector::generate(std::size_t length) noexcept
    -> std::expected<InitializationVector, std::string_view>
{
    if (auto check = validate_length(length); !check)
    {
        return std::unexpected(error_message(check.error()));
    }

    Buffer buf{};
    if (!fill_csprng(std::span<std::byte> { buf.data(), length }))
    {
        return std::unexpected(error_message(IvError::EntropyFailure));
    }

    return InitializationVector(buf, length);
}

} // namespace shd
