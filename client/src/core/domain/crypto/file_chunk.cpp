#include "file_chunk.hpp"

#include <utility>

namespace client::domain
{

FileChunk::FileChunk(
    std::uint64_t offset,
    std::vector<std::byte> bytes
) noexcept
    : offset_(offset)
    , bytes_(std::move(bytes))
{}

auto FileChunk::create(
    std::uint64_t offset,
    std::vector<std::byte> bytes
) noexcept
    -> FileChunk
{
    return FileChunk(offset, std::move(bytes));
}

} // namespace client::domain
