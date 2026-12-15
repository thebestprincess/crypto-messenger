#include "local_file_system.hpp"

#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <system_error>
#include <unistd.h>
#include <utility>

namespace client::adapters::driven
{
namespace
{

namespace fs = std::filesystem;
using domain::ServerError;
using domain::ServerErrorKind;
using ports::ServerResult;

class FileSource final : public ports::driven::IFileSource
{
public:
    FileSource(
        fs::path path,
        std::uintmax_t size
    )
        : path_(std::move(path))
        , input_(path_, std::ios::binary)
        , size_(size)
    {}

    auto is_open() const -> bool { return input_.is_open(); }
    auto path() const noexcept -> const fs::path& override { return path_; }
    auto size() const noexcept -> std::uintmax_t override { return size_; }

    auto read(std::span<std::byte> buffer)
        -> ServerResult<ports::driven::FileRead> override
    {
        input_.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
        if (input_.bad() || (input_.fail() && !input_.eof()))
        {
            return std::unexpected(ServerError { ServerErrorKind::LocalStorage, "Could not read the file" });
        }

        const auto size { static_cast<std::size_t>(input_.gcount()) };
        const bool last { input_.eof() || input_.peek() == std::char_traits<char>::eof() };
        return ports::driven::FileRead { size, last };
    }

private:
    fs::path path_;
    std::ifstream input_;
    std::uintmax_t size_;
};

class IncomingFile final : public ports::driven::IIncomingFile
{
public:
    IncomingFile(
        fs::path directory,
        fs::path name
    )
        : directory_(std::move(directory))
        , name_(std::move(name))
        , temporary_((directory_ / ".received-XXXXXX").string())
        , descriptor_(::mkstemp(temporary_.data()))
    {}

    ~IncomingFile() override
    {
        if (descriptor_ >= 0)
        {
            ::close(descriptor_);
            ::unlink(temporary_.c_str());
        }
        if (published_ && !keep_)
        {
            ::unlink(published_->c_str());
        }
    }

    auto is_open() const -> bool { return descriptor_ >= 0; }

    auto append(std::span<const std::byte> bytes)
        -> ServerResult<void> override
    {
        if (!std::in_range<off_t>(bytes.size()) || published_
            || static_cast<off_t>(bytes.size()) > std::numeric_limits<off_t>::max() - written_)
        {
            return std::unexpected(ServerError { ServerErrorKind::InvalidResponse, "Incoming file is too large" });
        }

        off_t offset { written_ };
        while (!bytes.empty())
        {
            const auto result { ::pwrite(descriptor_, bytes.data(), bytes.size(), offset) };
            if (result < 0 && errno == EINTR)
            {
                continue;
            }
            if (result <= 0)
            {
                return std::unexpected(ServerError { ServerErrorKind::LocalStorage, "Could not write the received chunk" });
            }
            bytes = bytes.subspan(static_cast<std::size_t>(result));
            offset += result;
        }
        written_ = offset;
        return {};
    }

    auto publish()
        -> ServerResult<fs::path> override
    {
        if (published_)
        {
            return *published_;
        }

        auto candidate { directory_ / name_ };
        for (std::size_t copy { 1 }; ; ++copy)
        {
            std::error_code error;
            fs::create_hard_link(temporary_, candidate, error);
            if (!error)
            {
                published_.emplace(std::move(candidate));
                return *published_;
            }
            if (error != std::errc::file_exists)
            {
                return std::unexpected(ServerError { ServerErrorKind::LocalStorage, "Could not publish the received file: " + error.message() });
            }

            const auto suffix { "_copy" + std::to_string(copy) + name_.extension().string() };
            auto stem { name_.stem().string() };
            if (suffix.size() >= 255)
            {
                return std::unexpected(ServerError { ServerErrorKind::InvalidResponse, "File extension is too long to add a copy suffix" });
            }

            if (const auto max_stem { 255 - suffix.size() }; stem.size() > max_stem)
            {
                auto length { max_stem };
                while (length > 0 && (static_cast<unsigned char>(stem[length]) & 0xC0U) == 0x80U)
                {
                    --length;
                }
                stem.resize(length);
            }
            candidate = directory_ / (stem + suffix);
        }
    }

    void keep() noexcept override { keep_ = true; }

private:
    fs::path directory_;
    fs::path name_;
    std::string temporary_;
    int descriptor_;
    off_t written_ {};
    std::optional<fs::path> published_;
    bool keep_ {};
};

} // namespace

LocalFileSystem::LocalFileSystem(fs::path directory)
    : directory_(std::move(directory))
{}

auto LocalFileSystem::open_source(const fs::path& path) const
    -> ServerResult<std::unique_ptr<ports::driven::IFileSource>>
{
    std::error_code error;
    const auto full_path { fs::absolute(path, error) };
    if (error || !fs::is_regular_file(full_path, error))
    {
        return std::unexpected(ServerError { ServerErrorKind::InvalidRequest, "Choose an existing regular file" });
    }

    const auto size { fs::file_size(full_path, error) };
    if (error)
    {
        return std::unexpected(ServerError { ServerErrorKind::LocalStorage, "Could not read the file size" });
    }

    auto source { std::make_unique<FileSource>(full_path, size) };
    if (!source->is_open())
    {
        return std::unexpected(ServerError { ServerErrorKind::LocalStorage, "Could not open the file for reading" });
    }
    return source;
}

auto LocalFileSystem::create_incoming(std::string_view name) const
    -> ServerResult<std::unique_ptr<ports::driven::IIncomingFile>>
{
    if (!shd::EncryptedFragment::valid_file_name(name))
    {
        return std::unexpected(ServerError { ServerErrorKind::InvalidResponse, "Invalid received file name" });
    }

    std::error_code error;
    const auto full_directory { fs::absolute(directory_, error) };
    if (!error)
    {
        fs::create_directories(full_directory, error);
    }
    if (error)
    {
        return std::unexpected(ServerError { ServerErrorKind::LocalStorage, "Could not create the received files directory" });
    }

    auto file { std::make_unique<IncomingFile>(full_directory, fs::path{name}) };
    if (!file->is_open())
    {
        return std::unexpected(ServerError { ServerErrorKind::LocalStorage, "Could not create a temporary file" });
    }
    return file;
}

} // namespace client::adapters::driven
