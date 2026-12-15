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
    ports::driven::ILocalChatRepository& chats,
    ports::driven::ISessionKeyStore& store
)
    : chats_(chats)
    , store_(store)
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
    if (*saved && (**saved).state() == State::Closed)
    {
        return closed_chat();
    }

    auto restored { store_.load(chat) };
    if (!restored)
    {
        return std::unexpected(restored.error());
    }
    if (*restored)
    {
        const auto& exchange { **restored };
        if (*saved && exchange.peer_key
            && exchange.session_key.size() != shd::get_key_size_bytes((**saved).config().algorithm()))
        {
            return std::unexpected(ServerError {
                ServerErrorKind::KeyExchange, "The saved key does not match the chat's algorithm"
            });
        }
        return exchanges_.try_emplace(chat, std::move(**restored)).first->second->public_key;
    }
    if (*saved && (**saved).state() == State::Active)
    {
        return std::unexpected(ServerError {
            ServerErrorKind::KeyExchange, "This active chat has no saved key. Create a new secret chat to continue."
        });
    }

    try
    {
        auto pair { domain::DhService::generate_key_pair() };
        auto public_key { shd::DhPublicKey::create(pair.public_key) };
        if (public_key)
        {
            Exchange exchange { std::move(*public_key), std::move(pair.private_key), std::nullopt, {} };
            if (const auto persisted { store_.save(chat, exchange) }; !persisted)
            {
                return std::unexpected(persisted.error());
            }
            const auto entry { exchanges_.try_emplace(chat, std::move(exchange)).first };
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

        Exchange completed { exchange.public_key, {}, peer_key, std::move(key) };
        if (const auto persisted { store_.save(chat, completed) }; !persisted)
        {
            return std::unexpected(persisted.error());
        }
        exchange = std::move(completed);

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

auto ChatKeyExchange::read_key(shd::ChatId chat) const
    -> ports::ServerResult<shd::SecureBuffer>
{
    const std::scoped_lock lock(mutex_);
    const auto existing { exchanges_.find(chat) };
    if (existing != exchanges_.end() && !existing->second)
    {
        return closed_chat();
    }
    if (existing == exchanges_.end() || existing->second->session_key.empty())
    {
        return std::unexpected(ServerError {
            ServerErrorKind::KeyExchange, "The chat's session key is unavailable"
        });
    }
    return shd::SecureBuffer::from_span(existing->second->session_key.span());
}

auto ChatKeyExchange::close(shd::ChatId chat)
    -> ports::ServerResult<void>
{
    const std::scoped_lock lock(mutex_);
    exchanges_.try_emplace(chat, std::nullopt).first->second.reset();
    if (cleared_.contains(chat))
    {
        return {};
    }
    const auto erased { store_.erase(chat) };
    if (erased)
    {
        cleared_.insert(chat);
    }
    return erased;
}

} // namespace client::app
