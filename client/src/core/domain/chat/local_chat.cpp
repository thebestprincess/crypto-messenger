#include "local_chat.hpp"

#include <magic_enum/magic_enum.hpp>

#include <limits>

namespace client::domain
{
namespace
{

auto valid_config(shd::ChatConfig config) noexcept
    -> bool
{
    return magic_enum::enum_contains(config.algorithm())
        && magic_enum::enum_contains(config.mode())
        && shd::ChatConfig::create(config.algorithm(), config.mode(), config.pad()).has_value();
}

} // namespace

LocalChat::LocalChat(
    shd::ChatId chat,
    shd::UserId peer,
    shd::ChatConfig config,
    State state,
    std::uint64_t unread_count,
    std::string_view name
)
    : chat_(chat)
    , peer_(peer)
    , config_(config)
    , state_(state)
    , unread_count_(unread_count)
    , name_(name)
{}

auto LocalChat::validate_details(
    shd::ChatConfig config,
    std::string_view name
) noexcept
    -> std::expected<void, LocalChatError>
{
    if (name.empty() || name.size() > name_length)
    {
        return std::unexpected(LocalChatError::InvalidName);
    }
    if (!valid_config(config))
    {
        return std::unexpected(LocalChatError::InvalidConfig);
    }

    return {};
}

auto LocalChat::validate_fields(
    shd::ChatConfig config,
    State state,
    std::string_view name
) noexcept
    -> std::expected<void, LocalChatError>
{
    if (const auto details { validate_details(config, name) }; !details)
    {
        return details;
    }
    if (!magic_enum::enum_contains(state))
    {
        return std::unexpected(LocalChatError::InvalidState);
    }
    return {};
}

auto LocalChat::create(
    shd::ChatId chat,
    shd::UserId peer,
    shd::ChatConfig config,
    State state,
    std::string_view name
)
    -> std::expected<LocalChat, LocalChatError>
{
    if (const auto validation { validate_fields(config, state, name) }; !validation)
    {
        return std::unexpected(validation.error());
    }

    return LocalChat(chat, peer, config, state, 0, name);
}

auto LocalChat::restore(
    shd::ChatId chat,
    shd::UserId peer,
    shd::ChatConfig config,
    State state,
    std::uint64_t unread_count,
    std::string_view name
)
    -> std::expected<LocalChat, LocalChatError>
{
    if (const auto validation { validate_fields(config, state, name) }; !validation)
    {
        return std::unexpected(validation.error());
    }
    if (unread_count != 0 && state < State::Active)
    {
        return std::unexpected(LocalChatError::InvalidHistory);
    }

    return LocalChat(chat, peer, config, state, unread_count, name);
}

auto LocalChat::id() const noexcept -> shd::ChatId { return chat_; }
auto LocalChat::peer() const noexcept -> shd::UserId { return peer_; }
auto LocalChat::config() const noexcept -> shd::ChatConfig { return config_; }
auto LocalChat::state() const noexcept -> State { return state_; }
auto LocalChat::unread_count() const noexcept -> std::uint64_t { return unread_count_; }
auto LocalChat::name() const noexcept -> std::string_view { return name_; }

auto LocalChat::transition_to(State next) noexcept
    -> std::expected<void, LocalChatError>
{
    // A server snapshot can skip states that the client did not observe.
    if (!magic_enum::enum_contains(next) || next < state_)
    {
        return std::unexpected(LocalChatError::InvalidTransition);
    }

    state_ = next;
    return {};
}

auto LocalChat::record_message(bool unread) noexcept
    -> std::expected<void, LocalChatError>
{
    if (state_ != State::Active)
    {
        return std::unexpected(state_ == State::Closed
            ? LocalChatError::Closed
            : LocalChatError::InvalidState);
    }
    if (unread && unread_count_ == std::numeric_limits<std::uint64_t>::max())
    {
        return std::unexpected(LocalChatError::UnreadOverflow);
    }

    unread_count_ += static_cast<std::uint64_t>(unread);
    return {};
}

void LocalChat::mark_read() noexcept
{
    unread_count_ = 0;
}

} // namespace client::domain
