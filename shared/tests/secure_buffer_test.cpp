#include "shared/secure_buffer.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <format>
#include <sstream>
#include <type_traits>
#include <utility>

namespace
{

static_assert(!std::is_copy_constructible_v<shd::SecureBuffer>);
static_assert(!std::is_copy_assignable_v<shd::SecureBuffer>);
static_assert(std::is_nothrow_move_constructible_v<shd::SecureBuffer>);
static_assert(std::is_nothrow_move_assignable_v<shd::SecureBuffer>);

TEST(SecureBufferTest, EmptyAndZeroInitializedBuffers)
{
    const shd::SecureBuffer empty;
    EXPECT_TRUE(empty.empty());
    EXPECT_EQ(empty.data(), nullptr);
    EXPECT_TRUE(shd::SecureBuffer::from_span({}).empty());
    EXPECT_TRUE(shd::SecureBuffer::from_view({}).empty());

    const shd::SecureBuffer allocated { 16 };
    EXPECT_EQ(allocated.size(), 16U);
    EXPECT_TRUE(std::ranges::all_of(allocated.span(), [](auto byte) { return byte == std::byte{}; }));
}

TEST(SecureBufferTest, OwnsInputBytesIncludingEmbeddedNul)
{
    std::array source { std::byte{1}, std::byte{2} };
    auto buffer { shd::SecureBuffer::from_span(source) };
    source.front() = std::byte{3};
    EXPECT_EQ(buffer.span().front(), std::byte{1});

    const std::string_view value { "a\0b", 3 };
    const auto from_view { shd::SecureBuffer::from_view(value) };
    EXPECT_TRUE(std::ranges::equal(from_view.span(), std::as_bytes(std::span{value})));
}

TEST(SecureBufferTest, MovesOwnershipAndClearsMovedFromView)
{
    auto source { shd::SecureBuffer::from_view("sample") };
    const auto* address { source.data() };
    auto moved { std::move(source) };
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(source.data(), nullptr);
    EXPECT_EQ(moved.data(), address);

    shd::SecureBuffer destination { 32 };
    destination = std::move(moved);
    EXPECT_TRUE(moved.span().empty());
    EXPECT_EQ(destination.data(), address);
    EXPECT_EQ(destination.size(), 6U);
}

TEST(SecureBufferTest, RedactsStreamAndFormatOutput)
{
    const auto buffer { shd::SecureBuffer::from_view("sample-secret") };
    std::ostringstream stream;
    stream << buffer;
    EXPECT_EQ(stream.str(), "[REDACTED]");
    EXPECT_EQ(std::format("buffer={}", buffer), "buffer=[REDACTED]");
}

} // namespace
