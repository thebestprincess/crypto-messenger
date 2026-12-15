#pragma once

#include "core/ports/driven/file_system.hpp"

namespace client::adapters::driven
{

class LocalFileSystem final : public ports::driven::IFileSystem
{
public:
    explicit LocalFileSystem(std::filesystem::path directory);

    [[nodiscard]] auto open_source(const std::filesystem::path& path) const
        -> ports::ServerResult<std::unique_ptr<ports::driven::IFileSource>> override;
    [[nodiscard]] auto create_incoming(std::string_view name) const
        -> ports::ServerResult<std::unique_ptr<ports::driven::IIncomingFile>> override;

private:
    std::filesystem::path directory_;
};

} // namespace client::adapters::driven
