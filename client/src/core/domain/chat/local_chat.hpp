#ifndef CLIENT_DOMAIN_CHAT_LOCAL_CHAT_HPP
#define CLIENT_DOMAIN_CHAT_LOCAL_CHAT_HPP

#include "shared/chat_config.hpp"
#include "shared/ids.hpp"

#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <string_view>

namespace client::domain
{

enum class LocalChatError
{
    InvalidName,
    InvalidConfig,
    InvalidState,
    InvalidHistory,
    InvalidTransition,
    Closed,
    UnreadOverflow,
};

class LocalChat final
{
public:
    enum class State : std::uint8_t
    {
        Created = 0,
        Waiting_for_peer = 1,
        Active = 2,
        Closed = 3,
    };

    static constexpr std::size_t name_length { 32UZ };

private:
    LocalChat(
        shd::ChatId chat,
        shd::UserId peer,
        shd::ChatConfig config,
        State state,
        std::uint64_t unread_count,
        std::string_view name
    );

    [[nodiscard]]
    static auto validate_fields(shd::ChatConfig config, State state, std::string_view name) noexcept
        -> std::expected<void, LocalChatError>;

    shd::ChatId chat_;
    shd::UserId peer_;
    shd::ChatConfig config_;
    State state_;
    std::uint64_t unread_count_;
    std::string name_;

public:
    [[nodiscard]]
    static auto validate_details(shd::ChatConfig config, std::string_view name) noexcept
        -> std::expected<void, LocalChatError>;

    [[nodiscard]]
    static auto create(
        shd::ChatId chat,
        shd::UserId peer,
        shd::ChatConfig config,
        State state,
        std::string_view name
    ) -> std::expected<LocalChat, LocalChatError>;

    [[nodiscard]]
    static auto restore(
        shd::ChatId chat,
        shd::UserId peer,
        shd::ChatConfig config,
        State state,
        std::uint64_t unread_count,
        std::string_view name
    ) -> std::expected<LocalChat, LocalChatError>;

    [[nodiscard]] auto transition_to(State next) noexcept -> std::expected<void, LocalChatError>;
    [[nodiscard]] auto record_message(bool unread) noexcept -> std::expected<void, LocalChatError>;
    void mark_read() noexcept;

public:
    [[nodiscard]] auto id() const noexcept -> shd::ChatId;
    [[nodiscard]] auto peer() const noexcept -> shd::UserId;
    [[nodiscard]] auto config() const noexcept -> shd::ChatConfig;
    [[nodiscard]] auto state() const noexcept -> State;
    [[nodiscard]] auto unread_count() const noexcept -> std::uint64_t;
    [[nodiscard]] auto name() const noexcept -> std::string_view;
};

} // namespace client::domain

#endif // CLIENT_DOMAIN_CHAT_LOCAL_CHAT_HPP
