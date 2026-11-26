#include "secure_buffer.hpp"

#include <new>
#include <utility>

namespace shd
{
SecureBuffer::SecureBuffer(std::size_t size)
{
    if (size == 0)
    {
        return;
    }
    auto* ptr = static_cast<std::byte*>(
        ::new std::byte[size]{}
    );
    data_ = ptr;
    size_ = size;
    clear_memory();
}

SecureBuffer::SecureBuffer(SecureBuffer&& other) noexcept
    : data_(std::exchange(other.data_, nullptr))
    , size_(std::exchange(other.size_, 0))
{}

auto SecureBuffer::operator=(SecureBuffer&& other) noexcept
    -> SecureBuffer&
{
    if (this != &other)
    {
        reset();
        data_ = std::exchange(other.data_, nullptr);
        size_ = std::exchange(other.size_, 0);
    }
    return *this;
}

SecureBuffer::~SecureBuffer() noexcept
{
    reset();
}

auto SecureBuffer::from_view(std::string_view sv)
    -> SecureBuffer
{
    SecureBuffer buf(sv.size());
    if (!sv.empty())
    {
        std::memcpy(buf.data_, sv.data(), sv.size());
    }
    return buf;
}

 auto SecureBuffer::from_span(std::span<const std::byte> sp)
    -> SecureBuffer
{
    SecureBuffer buf(sp.size());
    if (!sp.empty())
    {
        std::memcpy(buf.data_, sp.data(), sp.size());
    }
    return buf;
}

auto SecureBuffer::empty() const noexcept
    -> bool
{
    return size_ == 0;
}

auto SecureBuffer::size() const noexcept
    -> std::size_t
{
    return size_;
}

auto SecureBuffer::data() noexcept
    -> std::byte*
{
    return data_;
}

auto SecureBuffer::data() const noexcept
    -> const std::byte*
{
    return data_;
}

auto SecureBuffer::span() noexcept
    -> std::span<std::byte>
{
    return {data_, size_};
}

auto SecureBuffer::span() const noexcept
    -> std::span<const std::byte>
{
    return {data_, size_};
}

auto SecureBuffer::reset() noexcept
    -> void
{
    if (data_ != nullptr && size_ > 0)
    {
        clear_memory();
        ::delete[] data_;
    }
    data_ = nullptr;
    size_ = 0;
}

auto SecureBuffer::clear_memory() noexcept
    -> void
{
    volatile std::byte* p = data_;
    for (auto i { 0UZ }; i < size_; ++i)
    {
        p[i] = std::byte{0};
    }
}

auto operator<<(
    std::ostream& os,
    const SecureBuffer&
)
    -> std::ostream&
{
    return os << "[REDACTED]";
}

} // namespace shd
