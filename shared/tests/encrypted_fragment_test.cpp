#include "shared/encrypted_fragment.hpp"

#include <gtest/gtest.h>

#include <limits>
#include <utility>

namespace
{

using Fragment = shd::EncryptedFragment;
using Type = Fragment::PayloadType;
using shd::FragmentError;

constexpr auto message { shd::MessageId::create(7).value() };
constexpr auto sender { shd::UserId::create(11).value() };
constexpr auto chat { shd::ChatId::create(13).value() };
constexpr auto timestamp { shd::TimestampTz::from_epoch_us(1'234'567) };

auto make_fragment(std::size_t size, Type type = Type::Text, std::uint32_t index = 0, bool last = true,
    std::optional<std::string> name = {}, std::optional<std::uint32_t> plaintext_size = {},
    std::optional<shd::InitializationVector> iv = {})
{
    return Fragment::create(message, sender, chat, timestamp, iv, index, last, type,
        std::vector<std::byte>(size, std::byte{42}), std::move(name), plaintext_size);
}

TEST(EncryptedFragmentTest, PreservesFileMetadataAndTransfersCiphertextOwnership)
{
    const std::array<std::byte, 16> iv_bytes {};
    const auto iv { shd::InitializationVector::from_bytes(iv_bytes, iv_bytes.size()).value() };
    auto fragment { make_fragment(16, Type::File, 0, true, "notes.txt", 12, iv) };
    ASSERT_TRUE(fragment);
    EXPECT_EQ(fragment->message_id(), message);
    EXPECT_EQ(fragment->sender_id(), sender);
    EXPECT_EQ(fragment->chat_id(), chat);
    EXPECT_EQ(fragment->timestamp(), timestamp);
    EXPECT_EQ(fragment->iv(), iv);
    EXPECT_EQ(fragment->chunk_index(), 0U);
    EXPECT_TRUE(fragment->is_last_chunk());
    EXPECT_EQ(fragment->payload_type(), Type::File);
    EXPECT_EQ(fragment->file_name(), "notes.txt");
    EXPECT_EQ(fragment->plaintext_size(), 12U);
    EXPECT_EQ(fragment->payload().size(), 16U);
    EXPECT_EQ(std::move(*fragment).take_payload(), std::vector<std::byte>(16, std::byte{42}));
}

TEST(EncryptedFragmentTest, EnforcesPayloadSizeBoundaries)
{
    const auto empty { make_fragment(0) };
    const auto too_big { make_fragment(Fragment::max_payload_bytes + 1) };
    ASSERT_FALSE(empty);
    ASSERT_FALSE(too_big);
    EXPECT_EQ(empty.error(), FragmentError::EmptyPayload);
    EXPECT_EQ(too_big.error(), FragmentError::PayloadTooLarge);
    EXPECT_TRUE(make_fragment(1));
    EXPECT_TRUE(make_fragment(Fragment::max_payload_bytes));
}

TEST(EncryptedFragmentTest, RejectsInvalidMetadataAtConstruction)
{
    const auto text_continuation { make_fragment(16, Type::Text, 1) };
    const auto missing_name { make_fragment(16, Type::File) };
    const auto misplaced_size { make_fragment(16, Type::File, 0, false, "notes.txt", 12) };
    const auto invalid_size { make_fragment(16, Type::Text, 0, true, {}, 16) };
    for (const auto* result : {&text_continuation, &missing_name, &misplaced_size, &invalid_size})
    {
        ASSERT_FALSE(*result);
        EXPECT_EQ(result->error(), FragmentError::InvalidMetadata);
    }
}

TEST(EncryptedFragmentTest, ValidatesFileNamesAndChunkSequenceMetadata)
{
    for (const auto invalid : {"", ".", "..", "a/b", "a\\b", "a\nb", "a\x7f"})
    {
        EXPECT_FALSE(Fragment::valid_file_name(invalid));
    }
    EXPECT_FALSE(Fragment::valid_file_name(std::string_view{"a\0b", 3}));
    EXPECT_TRUE(Fragment::valid_file_name(std::string(255, 'a')));
    EXPECT_FALSE(Fragment::valid_file_name(std::string(256, 'a')));

    constexpr auto max_index { std::numeric_limits<std::uint32_t>::max() };
    EXPECT_TRUE(Fragment::valid_metadata(Type::Text, 0, true, {}));
    EXPECT_FALSE(Fragment::valid_metadata(Type::Text, 0, false, {}));
    EXPECT_FALSE(Fragment::valid_metadata(Type::Text, 0, true, "text.txt"));
    EXPECT_TRUE(Fragment::valid_metadata(Type::File, 0, false, "file.bin"));
    EXPECT_FALSE(Fragment::valid_metadata(Type::File, 0, true, "../file.bin"));
    EXPECT_FALSE(Fragment::valid_metadata(Type::File, 1, true, "file.bin"));
    EXPECT_TRUE(Fragment::valid_metadata(Type::File, 1, false, {}));
    EXPECT_FALSE(Fragment::valid_metadata(Type::File, max_index, false, {}));
    EXPECT_TRUE(Fragment::valid_metadata(Type::File, max_index, true, {}));
    EXPECT_FALSE(Fragment::valid_metadata(static_cast<Type>(255), 0, true, {}));
}

TEST(EncryptedFragmentTest, EnforcesAlignmentAndFinalZerosPaddingMetadata)
{
    using shd::Algorithm;
    using shd::ChatConfig;
    using shd::Mode;
    using shd::Padding;
    const auto zeros { ChatConfig::create(Algorithm::Camellia128, Mode::CBC, Padding::Zeros).value() };
    const auto ctr { ChatConfig::create(Algorithm::RC5_32_12_16, Mode::CTR, Padding::None).value() };
    const auto pkcs { ChatConfig::create(Algorithm::Camellia128, Mode::ECB, Padding::PKCS7).value() };

    EXPECT_TRUE(Fragment::valid_ciphertext_size(zeros, false, 16, {}));
    EXPECT_FALSE(Fragment::valid_ciphertext_size(zeros, false, 16, 12));
    EXPECT_FALSE(Fragment::valid_ciphertext_size(zeros, true, 16, {}));
    EXPECT_TRUE(Fragment::valid_ciphertext_size(zeros, true, 16, 0));
    EXPECT_TRUE(Fragment::valid_ciphertext_size(zeros, true, 32, 31));
    EXPECT_FALSE(Fragment::valid_ciphertext_size(zeros, true, 32, 15));
    EXPECT_FALSE(Fragment::valid_ciphertext_size(zeros, true, 32, 32));

    EXPECT_TRUE(Fragment::valid_ciphertext_size(ctr, true, 7, {}));
    EXPECT_FALSE(Fragment::valid_ciphertext_size(ctr, false, 7, {}));
    EXPECT_TRUE(Fragment::valid_ciphertext_size(ctr, false, 8, {}));
    EXPECT_FALSE(Fragment::valid_ciphertext_size(ctr, true, 0, {}));
    EXPECT_FALSE(Fragment::valid_ciphertext_size(ctr, true, Fragment::max_payload_bytes + 1, {}));

    EXPECT_TRUE(Fragment::valid_ciphertext_size(pkcs, true, 16, {}));
    EXPECT_FALSE(Fragment::valid_ciphertext_size(pkcs, true, 15, {}));
    EXPECT_FALSE(Fragment::valid_ciphertext_size(pkcs, true, 16, 15));
}

} // namespace
