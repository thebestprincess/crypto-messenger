#include "shared/iv.hpp"

#include <gtest/gtest.h>

namespace
{

using Iv = shd::InitializationVector;

TEST(InitializationVectorTest, RejectsInvalidLengths)
{
    for (const auto length : {0UZ, Iv::max_bytes + 1})
    {
        const auto expected { length == 0 ? shd::IvError::ZeroLength : shd::IvError::TooLarge };
        const auto restored { Iv::from_bytes({}, length) };
        const auto generated { Iv::generate(length) };
        ASSERT_FALSE(restored);
        ASSERT_FALSE(generated);
        EXPECT_EQ(restored.error(), expected);
        EXPECT_EQ(generated.error(), expected);
    }
    const auto mismatch { Iv::from_bytes({}, 1) };
    ASSERT_FALSE(mismatch);
    EXPECT_EQ(mismatch.error(), shd::IvError::SizeMismatch);
}

TEST(InitializationVectorTest, CopiesInputAndComparesLengthAndBytes)
{
    std::array input { std::byte{1}, std::byte{2} };
    const auto iv { Iv::from_bytes(input, input.size()) };
    ASSERT_TRUE(iv);
    EXPECT_EQ(iv->size(), input.size());
    EXPECT_EQ(*iv, Iv::from_bytes(input, input.size()).value());
    EXPECT_NE(*iv, Iv::from_bytes(std::span{input}.first(1), 1).value());

    input.back() = std::byte{3};
    EXPECT_NE(*iv, Iv::from_bytes(input, input.size()).value());
    EXPECT_EQ(iv->to_vector(), (std::vector{std::byte{1}, std::byte{2}}));
}

TEST(InitializationVectorTest, AcceptsAndGeneratesBothLengthBoundaries)
{
    std::array<std::byte, Iv::max_bytes> input {};
    for (const auto length : {1UZ, Iv::max_bytes})
    {
        auto restored { Iv::from_bytes(std::span{input}.first(length), length) };
        ASSERT_TRUE(restored);
        EXPECT_EQ(restored->size(), length);
#if defined(__linux__)
        auto generated { Iv::generate(length) };
        ASSERT_TRUE(generated);
        EXPECT_EQ(generated->bytes().size(), length);
#endif
    }
}

} // namespace
