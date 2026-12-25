#include "core/domain/crypto/key_exchange_service.hpp"
#include <gmock/gmock.h>

namespace client::test
{
namespace
{

TEST(DhServiceTest, BothParticipantsDeriveSameKeyOfConfiguredLength)
{
    const auto alice { domain::DhService::generate_key_pair() };
    const auto bob { domain::DhService::generate_key_pair() };
    const auto alice_secret { domain::DhService::evaluate_secret(alice.private_key, bob.public_key) };
    const auto bob_secret { domain::DhService::evaluate_secret(bob.private_key, alice.public_key) };
    for (const auto algorithm : magic_enum::enum_values<shd::Algorithm>())
    {
        SCOPED_TRACE(shd::algorithm_to_sv(algorithm));
        const auto alice_key { domain::DhService::get_key(alice_secret, algorithm) };
        const auto bob_key { domain::DhService::get_key(bob_secret, algorithm) };
        EXPECT_EQ(alice_key.size(), shd::get_key_size_bytes(algorithm));
        EXPECT_TRUE(std::ranges::equal(alice_key.span(), bob_key.span()));
    }
}

} // namespace
} // namespace client::test
