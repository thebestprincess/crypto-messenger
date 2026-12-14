#include "local_chat_sync.hpp"

#include <unordered_set>
#include <utility>

namespace client::app
{
namespace
{

using domain::LocalChat;
using domain::ServerError;
using domain::ServerErrorKind;
using ports::driven::LocalChatRepositoryError;

constexpr std::size_t max_attempts { 3 };

auto storage_error()
    -> std::unexpected<ServerError>
{
    return std::unexpected(ServerError{
        ServerErrorKind::LocalStorage,
        "Could not synchronize the local chat database"
    });
}

auto invalid_snapshot()
    -> std::unexpected<ServerError>
{
    return std::unexpected(ServerError{
        ServerErrorKind::InvalidResponse,
        "Server returned inconsistent chat data"
    });
}

} // namespace

LocalChatSync::LocalChatSync(
    ports::driven::IGetMyChats& remote,
    ports::driven::ILocalChatRepository& repository
)
    : remote_(remote)
    , repository_(repository)
{}

auto LocalChatSync::save(const LocalChat& snapshot)
    -> ports::ServerResult<LocalChat>
{
    for (auto attempt { 0UZ }; attempt < max_attempts; ++attempt)
    {
        auto stored { repository_.find_by_id(snapshot.id()) };
        if (!stored)
        {
            return storage_error();
        }
        if (!*stored)
        {
            const auto inserted { repository_.save(snapshot) };
            if (inserted)
            {
                return snapshot;
            }
            if (inserted.error() != LocalChatRepositoryError::AlreadyExists)
            {
                return storage_error();
            }
            continue;
        }

        const auto& previous { **stored };
        if (previous.peer() != snapshot.peer() || previous.name() != snapshot.name()
            || previous.config() != snapshot.config())
        {
            return invalid_snapshot();
        }
        if (previous.state() >= snapshot.state())
        {
            return previous;
        }

        auto updated { previous };
        if (!updated.transition_to(snapshot.state()))
        {
            return invalid_snapshot();
        }
        const auto saved { repository_.update(previous, updated) };
        if (saved)
        {
            return updated;
        }
        if (saved.error() != LocalChatRepositoryError::Conflict)
        {
            return storage_error();
        }
    }
    return storage_error();
}

auto LocalChatSync::refresh(const shd::SessionToken& token)
    -> ports::ServerResult<std::vector<ports::ChatSummary>>
{
    const auto remote { remote_.get_my_chats(token) };
    if (!remote)
    {
        return std::unexpected(remote.error());
    }

    std::unordered_set<shd::ChatId> ids;
    std::vector<LocalChat> snapshots;
    snapshots.reserve(remote->size());
    for (const auto& summary : *remote)
    {
        auto chat { LocalChat::create(summary.chat, summary.peer, summary.config, summary.state, summary.name) };
        if (!chat || !ids.insert(summary.chat).second
            || !std::in_range<std::int64_t>(summary.chat.value())
            || !std::in_range<std::int64_t>(summary.peer.value()))
        {
            return invalid_snapshot();
        }
        snapshots.push_back(std::move(*chat));
    }

    std::vector<ports::ChatSummary> chats;
    chats.reserve(snapshots.size());
    for (const auto& snapshot : snapshots)
    {
        const auto saved { save(snapshot) };
        if (!saved)
        {
            return std::unexpected(saved.error());
        }
        chats.push_back({
            saved->id(), saved->peer(), std::string(saved->name()), saved->state(), saved->config(),
            saved->unread_count()
        });
    }
    return chats;
}

auto LocalChatSync::update_state(
    const shd::SessionToken& token,
    shd::ChatId id,
    LocalChat::State state
)
    -> ports::ServerResult<LocalChat::State>
{
    bool refreshed {};
    for (auto attempt { 0UZ }; attempt < max_attempts; ++attempt)
    {
        const auto stored { repository_.find_by_id(id) };
        if (!stored)
        {
            return storage_error();
        }
        if (!*stored)
        {
            if (refreshed)
            {
                return invalid_snapshot();
            }
            const auto synced { refresh(token) };
            if (!synced)
            {
                return std::unexpected(synced.error());
            }
            refreshed = true;
            continue;
        }

        const auto& previous { **stored };
        if (previous.state() >= state)
        {
            return previous.state();
        }

        auto updated { previous };
        if (!updated.transition_to(state))
        {
            return invalid_snapshot();
        }
        const auto saved { repository_.update(previous, updated) };
        if (saved)
        {
            return updated.state();
        }
        if (saved.error() != LocalChatRepositoryError::Conflict)
        {
            return storage_error();
        }
    }
    return storage_error();
}

} // namespace client::app
