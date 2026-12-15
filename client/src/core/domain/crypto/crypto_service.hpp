#pragma once

#include "concepts.hpp"
#include "paddings.hpp"

#include <filesystem>
#include <fstream>
#include <format>
#include <future>
#include <ios>
#include <optional>
#include <span>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace client::domain
{

enum class CryptoOp : std::uint8_t { Encrypt, Decrypt };

template<CipherMode Mode>
class CipherContext final
{
    Mode mode_{};
    shd::Padding padding_type_;
    std::vector<std::byte> iv_;

public:
    explicit CipherContext(
        std::span<const std::byte> key,
        shd::Padding padding_type,
        std::span<const std::byte> iv = {}
    ) : padding_type_(padding_type)
    {
        if (iv.size() != Mode::IvSize)
        {
            throw std::invalid_argument("Invalid initial IV size");
        }
        mode_.set_key(key);
        if (!iv.empty()) iv_.assign_range(iv);
    }


    [[nodiscard]]
    std::future<void> process_file_async(
        const std::filesystem::path& input_path,
        const std::filesystem::path& output_path,
        CryptoOp op,
        std::optional<std::size_t> plaintext_size = {}
    ) {
        return std::async(
            std::launch::async,
            [this, input_path, output_path, op, plaintext_size]()
            {
                process_file(input_path, output_path, op, plaintext_size);
            }
        );
    }

    [[nodiscard]]
    std::future<size_t> async_encrypt(
        std::span<const std::byte> input,
        std::span<std::byte> output
    ) {
        return std::async(
            std::launch::async,
            [this, input, output]()
            {
                return encrypt_span(input, output);
            }
        );
    }

    [[nodiscard]]
    std::future<size_t> async_decrypt(
        std::span<const std::byte> input,
        std::span<std::byte> output,
        std::optional<std::size_t> plaintext_size = {}
    ) {
        return std::async(
            std::launch::async,
            [this, input, output, plaintext_size]()
            {
                return decrypt_span(input, output, plaintext_size);
            }
        );
    }


private:
    static constexpr size_t buffer_size { 512UZ * 1024UZ };
    static constexpr size_t block_size  { Mode::BlockSize };
    static_assert(buffer_size % block_size == 0);


    static std::ifstream open_input(const std::filesystem::path& path)
    {
        std::ifstream file(path, std::ios::binary);
        if (!file)
        {
            throw std::runtime_error(std::format("Failed to open input file: {}", path.string()));
        }
        return file;
    }

    static std::ofstream open_output(const std::filesystem::path& path)
    {
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        if (!file)
        {
            throw std::runtime_error(std::format("Failed to open output file: {}", path.string()));
        }
        return file;
    }

    static size_t read_chunk(std::ifstream& in, std::span<std::byte> buffer)
    {
        in.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
        return static_cast<size_t>(in.gcount());
    }

    static void write_chunk(std::ofstream& out, std::span<const std::byte> data)
    {
        out.write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
        if (!out)
        {
            throw std::runtime_error("Failed to write to output file");
        }
    }

    static bool at_eof(std::ifstream& in)
    {
        return in.peek() == std::char_traits<char>::eof();
    }

    void check_ciphertext_size(size_t size, bool last) const
    {
        if ((!last || padding_type_ != shd::Padding::None) && size % block_size != 0)
        {
            throw std::runtime_error("Corrupted ciphertext: size is not a multiple of block size");
        }
    }

    size_t pad_last_chunk(std::span<std::byte> buffer, size_t data_size)
    {
        const auto padded { add_padding<block_size>(buffer.first(data_size), buffer, padding_type_) };
        if (!padded)
        {
            throw std::runtime_error("Could not apply padding");
        }
        return *padded;
    }

    void encrypt_chunk(std::span<const std::byte> src, std::span<std::byte> dst,
                       std::vector<std::byte>& iv, bool is_last)
    {
        const auto next { mode_.encrypt_blocks(src, dst, iv) };
        if (!is_last)
        {
            iv.assign_range(next);
        }
    }

    void decrypt_chunk(std::span<const std::byte> src, std::span<std::byte> dst,
                       std::vector<std::byte>& iv, bool is_last)
    {
        const auto next { mode_.decrypt_blocks(src, dst, iv) };
        if (!is_last)
        {
            iv.assign_range(next);
        }
    }

    std::span<std::byte> unpad_last_chunk(
        std::span<std::byte> decrypted,
        std::optional<std::size_t> plaintext_size
    )
    {
        const auto result { remove_padding<block_size>(decrypted, padding_type_, plaintext_size) };
        if (!result)
        {
            throw std::runtime_error("Corrupted ciphertext: Invalid padding");
        }

        return decrypted.first(result->size());
    }

    void encrypt_stream(std::ifstream& in, std::ofstream& out)
    {
        std::vector<std::byte> input(buffer_size + block_size);
        std::vector<std::byte> output(buffer_size + block_size);
        std::vector<std::byte> iv { iv_ };

        while (in)
        {
            size_t size { read_chunk(in, std::span<std::byte>{input}.first(buffer_size)) };
            const bool is_last { at_eof(in) };
            if (is_last)
            {
                size = pad_last_chunk(input, size);
            }

            auto dst { std::span<std::byte>{output}.first(size) };
            encrypt_chunk(std::span<const std::byte>{input}.first(size), dst, iv, is_last);
            write_chunk(out, dst);
            if (is_last) break;
        }
    }

    void decrypt_stream(std::ifstream& in, std::ofstream& out, std::optional<std::size_t> remaining)
    {
        std::vector<std::byte> input(buffer_size);
        std::vector<std::byte> output(buffer_size);
        std::vector<std::byte> iv { iv_ };

        while (in)
        {
            const size_t size { read_chunk(in, input) };
            const bool is_last { at_eof(in) };
            check_ciphertext_size(size, is_last);

            auto dst { std::span<std::byte>{output}.first(size) };
            decrypt_chunk(std::span<const std::byte>{input}.first(size), dst, iv, is_last);

            if (is_last)
            {
                dst = unpad_last_chunk(dst, remaining);
            }
            else if (remaining)
            {
                if (*remaining < size)
                {
                    throw std::runtime_error("Incorrect plaintext size");
                }
                *remaining -= size;
            }
            write_chunk(out, dst);
            if (is_last) break;
        }
    }

    void process_file(const std::filesystem::path& input_path,
                      const std::filesystem::path& output_path,
                      CryptoOp op,
                      std::optional<std::size_t> plaintext_size)
    {
        auto in  { open_input(input_path) };
        auto out { open_output(output_path) };

        if (op == CryptoOp::Encrypt) encrypt_stream(in, out);
        else decrypt_stream(in, out, plaintext_size);

        if (in.bad())
        {
            throw std::runtime_error(std::format("Read error: {}", input_path.string()));
        }

        out.flush();
        if (!out)
        {
            throw std::runtime_error(std::format("Failed to flush output file: {}", output_path.string()));
        }
    }

    size_t encrypt_span(std::span<const std::byte> input, std::span<std::byte> output)
    {
        const auto padded { add_padding<block_size>(input, output, padding_type_) };
        if (!padded)
        {
            throw std::runtime_error("Could not apply padding to the output buffer");
        }
        const auto bytes { output.first(*padded) };
        mode_.encrypt_blocks(bytes, bytes, iv_);
        return *padded;
    }

    size_t decrypt_span(
        std::span<const std::byte> input,
        std::span<std::byte> output,
        std::optional<std::size_t> plaintext_size
    )
    {
        check_ciphertext_size(input.size(), true);

        if (output.size() < input.size())
        {
            throw std::length_error(std::format("Output buffer too small: need {}, got {}",
                                                input.size(), output.size()));
        }

        mode_.decrypt_blocks(input, output.first(input.size()), iv_);

        auto valid_data { unpad_last_chunk(output.first(input.size()), plaintext_size) };
        return valid_data.size();
    }
};


} // namespace shared
