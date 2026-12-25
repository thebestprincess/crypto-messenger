#include "core/domain/crypto/file_chunk.hpp"
#include <gmock/gmock.h>

namespace client::test
{
namespace
{

TEST(FileChunkTest, RetainsOffsetAndBinaryPayload)
{
    const std::vector<std::byte> bytes {std::byte{0}, std::byte{0xFF}};
    const auto chunk { domain::FileChunk::create(1ULL << 33, bytes) };

    EXPECT_EQ(chunk.offset(), 1ULL << 33);
    EXPECT_EQ(chunk.size(), bytes.size());
    EXPECT_THAT(chunk.bytes(), testing::ElementsAreArray(bytes));
    EXPECT_NE(chunk, domain::FileChunk::create(0, bytes));
}

} // namespace
} // namespace client::test
