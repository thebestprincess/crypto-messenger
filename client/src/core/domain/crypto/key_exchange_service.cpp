#include "key_exchange_service.hpp"

#include <boost/multiprecision/cpp_int.hpp>
#include <boost/multiprecision/cpp_int/import_export.hpp>
#include <openssl/rand.h>

#include <iterator>
#include <stdexcept>
#include <utility>

namespace client::domain
{
namespace
{

using BigInt = boost::multiprecision::cpp_int;

constexpr auto private_key_size { 32UZ };
constexpr auto group_size { DhService::PublicKey{}.size() };

auto import_unsigned(std::span<const std::byte> bytes)
    -> BigInt
{
    const auto* begin { reinterpret_cast<const unsigned char*>(bytes.data()) };

    BigInt number;
    boost::multiprecision::import_bits(number, begin, begin + bytes.size(), 8, true);

    return number;
}

auto export_unsigned(
    const BigInt& number,
    std::span<std::byte> output
)
    -> void
{
    auto* end { reinterpret_cast<unsigned char*>(output.data()) + output.size() };
    boost::multiprecision::export_bits(number, std::make_reverse_iterator(end), 8, false);
}

auto modulus()
    -> const BigInt&
{
    // RFC 3526 (id 14)
    static const BigInt mod {
        "0x"
        "FFFFFFFFFFFFFFFFC90FDAA22168C234C4C6628B80DC1CD1"
        "29024E088A67CC74020BBEA63B139B22514A08798E3404DD"
        "EF9519B3CD3A431B302B0A6DF25F14374FE1356D6D51C245"
        "E485B576625E7EC6F44C42E9A637ED6B0BFF5CB6F406B7ED"
        "EE386BFB5A899FA5AE9F24117C4B1FE649286651ECE45B3D"
        "C2007CB8A163BF0598DA48361C55D39A69163FA8FD24CF5F"
        "83655D23DCA3AD961C62F356208552BB9ED529077096966D"
        "670C354E4ABC9804F1746C08CA18217C32905E462E36CE3B"
        "E39E772C180E86039B2783A2EC07A28FB5C55DF06F4C52C9"
        "DE2BCBF6955817183995497CEA956AE515D2261898FA0510"
        "15728E5A8AACAA68FFFFFFFFFFFFFFFF"
    };

    return mod;
}

auto subgroup_order()
    -> const BigInt&
{
    static const BigInt order { (modulus() - 1) >> 1U };
    return order;
}

auto pow_mod(
    const BigInt& base,
    const BigInt& power,
    const BigInt& mod
)
    -> BigInt
{
    BigInt result { 1 };
    for (auto bit { boost::multiprecision::msb(power) + 1U }; bit != 0; --bit)
    {
        result = (result * result) % mod;
        if (boost::multiprecision::bit_test(power, bit - 1U))
        {
            result = (result * base) % mod;
        }
    }
    return result;
}

} // namespace

auto DhService::generate_key_pair()
    -> KeyPair
{
    shd::SecureBuffer private_key(private_key_size);
    BigInt exponent;
    do
    {
        if (RAND_priv_bytes(reinterpret_cast<unsigned char*>(private_key.data()), private_key_size) != 1)
        {
            throw std::runtime_error("Could not generate a DH private key");
        }
        exponent = import_unsigned(private_key.span());
    }
    while (exponent < 2);

    PublicKey public_key {};
    export_unsigned(pow_mod(BigInt{2}, exponent, modulus()), public_key);
    return {public_key, std::move(private_key)};
}

auto DhService::evaluate_secret(
    const shd::SecureBuffer& private_key,
    std::span<const std::byte> peer_public_key
)
    -> shd::SecureBuffer
{
    if (private_key.size() != private_key_size || peer_public_key.size() != group_size)
    {
        throw std::invalid_argument("Invalid DH key length");
    }

    const auto& p { modulus() };
    const auto& q { subgroup_order() };
    const auto exponent { import_unsigned(private_key.span()) };
    if (exponent < 2 || exponent >= q)
    {
        throw std::invalid_argument("Invalid DH private key");
    }

    const auto peer { import_unsigned(peer_public_key) };
    if (peer < 2 || peer > p - 2 || pow_mod(peer, q, p) != 1)
    {
        throw std::invalid_argument("Invalid peer DH public key");
    }

    shd::SecureBuffer secret(group_size);
    export_unsigned(pow_mod(peer, exponent, p), secret.span());
    return secret;
}

auto DhService::get_key(
    const shd::SecureBuffer& shared_secret,
    shd::Algorithm algorithm
)
    -> shd::SecureBuffer
{
    if (shared_secret.size() != group_size || !magic_enum::enum_contains(algorithm))
    {
        throw std::invalid_argument("Invalid DH secret length or algorithm");
    }
    {
        const auto secret { import_unsigned(shared_secret.span()) };
        if (secret < 2 || secret >= modulus())
        {
            throw std::invalid_argument("Invalid DH shared secret");
        }
    }

    const auto key_size { shd::get_key_size_bytes(algorithm) };
    return shd::SecureBuffer::from_span(shared_secret.span().last(key_size));
}

} // namespace client::domain
