#pragma once

#include "core/ports/dto/server_dtos.hpp"

#include <filesystem>
#include <memory>
#include <span>

namespace client::ports::driven
{

struct FileRead
{
    std::size_t size;
    bool last;
};

class IFileSource
{
public:
    virtual ~IFileSource() = default;
    [[nodiscard]] virtual auto path() const noexcept -> const std::filesystem::path& = 0;
    [[nodiscard]] virtual auto size() const noexcept -> std::uintmax_t = 0;
    [[nodiscard]] virtual auto read(std::span<std::byte> buffer) -> ServerResult<FileRead> = 0;
};

class IIncomingFile
{
public:
    virtual ~IIncomingFile() = default;
    [[nodiscard]] virtual auto append(std::span<const std::byte> bytes) -> ServerResult<void> = 0;
    [[nodiscard]] virtual auto publish() -> ServerResult<std::filesystem::path> = 0;
    virtual void keep() noexcept = 0;
};

class IFileSystem
{
public:
    virtual ~IFileSystem() = default;
    [[nodiscard]] virtual auto open_source(const std::filesystem::path& path) const
        -> ServerResult<std::unique_ptr<IFileSource>> = 0;
    [[nodiscard]] virtual auto create_incoming(std::string_view name) const
        -> ServerResult<std::unique_ptr<IIncomingFile>> = 0;
};

} // namespace client::ports::driven
