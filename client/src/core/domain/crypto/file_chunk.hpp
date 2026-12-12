#ifndef CLIENT_DOMAIN_CRYPTO_FILE_CHUNK_HPP
#define CLIENT_DOMAIN_CRYPTO_FILE_CHUNK_HPP

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace client::domain
{

class FileChunk final
{
public:
    FileChunk(const FileChunk&) = default;
    FileChunk(FileChunk&&) noexcept = default;
    auto operator=(const FileChunk&) -> FileChunk& = delete;
    auto operator=(FileChunk&&) -> FileChunk& = delete;

    [[nodiscard]]
    static auto create(std::uint64_t offset, std::vector<std::byte> bytes) noexcept -> FileChunk;

public:
    [[nodiscard]] auto offset() const noexcept -> std::uint64_t { return offset_; }
    [[nodiscard]] auto size() const noexcept -> std::size_t { return bytes_.size(); }
    [[nodiscard]] auto bytes() const & noexcept -> std::span<const std::byte> { return bytes_; }
    auto bytes() const && -> std::span<const std::byte> = delete;

public:
    friend bool operator==(const FileChunk&, const FileChunk&) = default;

private:
    FileChunk(std::uint64_t offset, std::vector<std::byte> bytes) noexcept;

    std::uint64_t offset_;
    std::vector<std::byte> bytes_;
};

} // namespace client::domain

#endif // CLIENT_DOMAIN_CRYPTO_FILE_CHUNK_HPP
