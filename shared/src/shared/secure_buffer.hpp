#ifndef SHARED_SECURE_BUFFER_HPP
#define SHARED_SECURE_BUFFER_HPP

#include <cstddef>
#include <cstring>
#include <ostream>
#include <span>
#include <string_view>

namespace shd
{

class SecureBuffer final
{
public:
    using value_type = std::byte;

    SecureBuffer() noexcept = default;
    explicit SecureBuffer(std::size_t size);

    SecureBuffer(const SecureBuffer&) = delete;
    SecureBuffer& operator=(const SecureBuffer&) = delete;

    SecureBuffer(SecureBuffer&& other) noexcept;
    SecureBuffer& operator=(SecureBuffer&& other) noexcept;

    ~SecureBuffer() noexcept;

    [[nodiscard]]
    static SecureBuffer from_view(std::string_view sv);
    [[nodiscard]]
    static SecureBuffer from_span(std::span<const std::byte> sp);

    [[nodiscard]] auto empty() const noexcept -> bool;
    [[nodiscard]] auto size() const noexcept -> std::size_t;

    [[nodiscard]] auto data() noexcept -> std::byte*;
    [[nodiscard]] auto data() const noexcept -> const std::byte*;

    [[nodiscard]] auto span() noexcept -> std::span<std::byte>;
    [[nodiscard]] auto span() const noexcept -> std::span<const std::byte>;

private:
    void reset() noexcept;
    void clear_memory() noexcept;

    std::byte* data_ { nullptr };
    std::size_t size_ { 0UZ };
};

std::ostream& operator<<(
    std::ostream& os,
    const SecureBuffer&
);

} // namespace shd

template <>
struct std::formatter<shd::SecureBuffer, char> : std::formatter<std::string_view, char>
{
    template <typename FormatContext>
    auto format(
        const shd::SecureBuffer&,
        FormatContext& ctx
    ) const
    {
        return std::formatter<std::string_view, char>::format("[REDACTED]", ctx);
    }
};

#endif // SHARED_SECURE_BUFFER_HPP
