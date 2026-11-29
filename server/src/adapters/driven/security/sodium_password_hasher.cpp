#include "sodium_password_hasher.hpp"
#include "core/ports/driven/password_hasher.hpp"

#include <sodium.h>

#include <expected>
#include <sodium/crypto_pwhash.h>
#include <stdexcept>
#include <string>

namespace server::adapters::driven
{
SodiumPasswordHasher::SodiumPasswordHasher()
{
    if (sodium_init() < 0)
    {
        throw std::runtime_error("Failed to inintialize libsodium.");
    }
}

auto SodiumPasswordHasher::hash(std::string_view raw) const noexcept
    -> std::expected<domain::PasswordHash, ports::driven::PasswordHasherError>
{
    if (raw.empty() || raw.size() > 128)
    {
        return std::unexpected(ports::driven::PasswordHasherError::InvalidPasswordFormat);
    }

    std::string out(crypto_pwhash_STRBYTES, '\0');
    const int result { crypto_pwhash_str(
            out.data(),
            raw.data(),
            raw.size(),
            crypto_pwhash_OPSLIMIT_INTERACTIVE,
            crypto_pwhash_MEMLIMIT_INTERACTIVE
    )};
    if (result != 0)
    {
        return std::unexpected(ports::driven::PasswordHasherError::MemoryAllocationFailure);
    }

    out.resize(std::char_traits<char>::length(out.c_str()));
    return wrap_hash(out);
}

auto SodiumPasswordHasher::verify(
    std::string_view raw,
    const domain::PasswordHash& hash
) const noexcept -> std::expected<bool, ports::driven::PasswordHasherError>
{
    if (raw.empty())
    {
        return false;
    }

    const int result { crypto_pwhash_str_verify(
        hash.hash_str().c_str(),
        raw.data(),
        raw.size()
    )};
    if (result != 0)
    {
        return std::unexpected(ports::driven::PasswordHasherError::VerificationFailure);
    }

    return true;
}

} // namespace server::adapters::driven
