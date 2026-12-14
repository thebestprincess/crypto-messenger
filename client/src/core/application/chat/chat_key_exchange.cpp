#include "chat_key_exchange.hpp"

#include "core/domain/crypto/key_exchange_service.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace client::app
{
namespace
{

using domain::ServerError;
using domain::ServerErrorKind;
using State = domain::LocalChat::State;

auto closed_chat()
    -> std::unexpected<ServerError>
{
    return std::unexpected(ServerError {
        ServerErrorKind::ChatClosed,
        "Chat is closed"
    });
}

auto storage_error()
    -> std::unexpected<ServerError>
{
    return std::unexpected(ServerError {
        ServerErrorKind::LocalStorage,
        "Could not read the local chat for key exchange"
    });
}

} // namespace

ChatKeyExchange::ChatKeyExchange(
    ports::driven::ILocalChatRepository& chats
)
    : chats_(chats)
{}

auto ChatKeyExchange::prepare(shd::ChatId chat)
    -> ports::ServerResult<shd::DhPublicKey>
{
    const std::scoped_lock lock(mutex_);

    const auto existing { exchanges_.find(chat) };
    if (existing != exchanges_.end())
    {
        if (!existing->second)
        {
            return closed_chat();
        }
        return existing->second->public_key;
    }

    const auto saved { chats_.find_by_id(chat) };
    if (!saved)
    {
        return storage_error();
    }
    if (*saved)
    {
        if ((**saved).state() == State::Closed)
        {
            return closed_chat();
        }
        if ((**saved).state() == State::Active)
        {
            return std::unexpected(ServerError {
                ServerErrorKind::KeyExchange,
                "The active chat's key is unavailable in this client session"
            });
        }
    }

    try
    {
        auto pair { domain::DhService::generate_key_pair() };
        auto public_key { shd::DhPublicKey::create(pair.public_key) };
        if (public_key)
        {
            const auto entry {
                exchanges_.try_emplace(
                    chat,
                    Exchange {
                        std::move(*public_key),
                        std::move(pair.private_key),
                        std::nullopt,
                        {}
                    }
                ).first
            };
            return entry->second->public_key;
        }
    }
    catch (const std::runtime_error&)
    {}

    return std::unexpected(ServerError {
        ServerErrorKind::KeyExchange,
        "Could not generate a DH key pair"
    });
}

auto ChatKeyExchange::complete(
    shd::ChatId chat,
    const shd::DhPublicKey& peer_key
)
    -> ports::ServerResult<bool>
{
    const std::scoped_lock lock(mutex_);

    const auto existing { exchanges_.find(chat) };
    if (existing == exchanges_.end())
    {
        return false;
    }
    if (!existing->second)
    {
        return closed_chat();
    }

    auto& exchange { *existing->second };
    if (exchange.peer_key)
    {
        if (!std::ranges::equal(exchange.peer_key->key(), peer_key.key()))
        {
            return std::unexpected(ServerError {
                ServerErrorKind::InvalidResponse,
                "Peer DH public key changed"
            });
        }
        return true;
    }

    const auto saved { chats_.find_by_id(chat) };
    if (!saved || !*saved)
    {
        return storage_error();
    }
    if ((**saved).state() == State::Closed)
    {
        existing->second.reset();
        return closed_chat();
    }

    try
    {
        const auto secret { domain::DhService::evaluate_secret(exchange.private_key, peer_key.key()) };
        auto key { domain::DhService::get_key(secret, (**saved).config().algorithm()) };

        exchange.peer_key.emplace(peer_key);
        exchange.session_key = std::move(key);
        exchange.private_key = {};

        return true;
    }
    catch (const std::invalid_argument&)
    {
        return std::unexpected(ServerError {
            ServerErrorKind::InvalidResponse,
            "Invalid peer DH public key"
        });
    }
}

auto ChatKeyExchange::has_key(shd::ChatId chat) const
    -> bool
{
    const std::scoped_lock lock(mutex_);
    const auto existing { exchanges_.find(chat) };
    return existing != exchanges_.end() && existing->second && !existing->second->session_key.empty();
}

auto ChatKeyExchange::close(shd::ChatId chat)
    -> void
{
    const std::scoped_lock lock(mutex_);
    const auto entry { exchanges_.try_emplace(chat, std::nullopt).first };
    entry->second.reset();
}

} // namespace client::app
