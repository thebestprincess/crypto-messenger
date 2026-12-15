#include "secret_service_key_store.hpp"

#include "core/domain/crypto/key_exchange_service.hpp"

#include <libsecret/secret.h>

#include <algorithm>
#include <array>
#include <memory>
#include <utility>

namespace client::adapters::driven
{
namespace
{

using ports::driven::StoredChatKeys;
using domain::ServerError;
using domain::ServerErrorKind;
using ports::ServerResult;
using Secret = std::unique_ptr<SecretValue, decltype(&secret_value_unref)>;
using SecretError = std::unique_ptr<GError, decltype(&g_error_free)>;

constexpr auto pending { std::byte{1} };
constexpr auto complete { std::byte{2} };
constexpr auto public_size { shd::DhPublicKey::key_size };
constexpr auto private_size { domain::DhService::private_key_size };
constexpr SecretSchema schema {
    .name = "org.crypto_messenger.SessionKey",
    .flags = SECRET_SCHEMA_NONE,
    .attributes = {{"profile", SECRET_SCHEMA_ATTRIBUTE_STRING}, {"chat", SECRET_SCHEMA_ATTRIBUTE_STRING}}
};

auto valid_session_size(std::size_t size)
    -> bool
{
    return std::ranges::contains(std::array{ 16UZ, 24UZ, 32UZ }, size);
}

auto invalid_record()
    -> std::unexpected<ServerError>
{
    return std::unexpected(ServerError { ServerErrorKind::KeyExchange, "The saved chat key record is invalid" });
}

auto decode(std::span<const std::byte> bytes)
    -> ServerResult<StoredChatKeys>
{
    if (bytes.size() < 1 + public_size)
    {
        return invalid_record();
    }

    const auto type { bytes.front() };
    auto own { shd::DhPublicKey::create(bytes.subspan(1, public_size)) };
    const auto extra { bytes.subspan(1 + public_size) };
    if (!own)
    {
        return invalid_record();
    }
    if (type == pending && extra.size() == private_size)
    {
        return StoredChatKeys { std::move(*own), shd::SecureBuffer::from_span(extra), std::nullopt, {} };
    }
    if (type == complete && extra.size() > public_size && valid_session_size(extra.size() - public_size))
    {
        auto peer { shd::DhPublicKey::create(extra.first(public_size)) };
        if (peer)
        {
            return StoredChatKeys {
                std::move(*own),
                {},
                std::move(*peer),
                shd::SecureBuffer::from_span(extra.subspan(public_size))
            };
        }
    }
    return invalid_record();
}

} // namespace

SecretServiceKeyStore::SecretServiceKeyStore(std::string profile)
    : profile_(std::move(profile))
{}

auto SecretServiceKeyStore::load(shd::ChatId chat)
    -> ServerResult<std::optional<StoredChatKeys>>
{
    const auto id { std::to_string(chat.value()) };
    GError* raw_error {};
    const Secret value {
        secret_password_lookup_binary_sync(
            &schema,
            nullptr,
            &raw_error,
            "profile",
            profile_.c_str(),
            "chat",
            id.c_str(),
            static_cast<const char*>(nullptr)
        ),
        secret_value_unref
    };

    const SecretError error { raw_error, g_error_free };
    if (error)
    {
        return std::unexpected(ServerError { ServerErrorKind::KeyExchange, "Could not read the chat key from the system keyring" });
    }
    if (!value)
    {
        return std::nullopt;
    }

    gsize length {};
    const auto bytes { secret_value_get(value.get(), &length) };
    auto record { decode({reinterpret_cast<const std::byte*>(bytes), length}) };
    if (!record)
    {
        return std::unexpected(record.error());
    }

    return std::optional{ std::move(*record) };
}

auto SecretServiceKeyStore::save(
    shd::ChatId chat,
    const StoredChatKeys& keys
)
    -> ServerResult<void>
{
    const bool ready { keys.peer_key.has_value() };
    if (ready ? !keys.private_key.empty() || !valid_session_size(keys.session_key.size())
              : keys.private_key.size() != private_size || !keys.session_key.empty())
    {
        return invalid_record();
    }

    const auto secret { ready ? keys.session_key.span() : keys.private_key.span() };
    shd::SecureBuffer bytes(1 + public_size + (ready ? public_size : 0UZ) + secret.size());
    bytes.data()[0] = ready ? complete : pending;
    auto output { std::ranges::copy(keys.public_key.key(), bytes.data() + 1).out };
    if (ready)
    {
        output = std::ranges::copy(keys.peer_key->key(), output).out;
    }
    std::ranges::copy(secret, output);

    const Secret value {
        secret_value_new(reinterpret_cast<const char*>(bytes.data()),
        static_cast<gssize>(bytes.size()), "application/octet-stream"),
        secret_value_unref
    };

    const auto id { std::to_string(chat.value()) };
    GError* raw_error {};
    const auto saved {
        secret_password_store_binary_sync(
            &schema,
            SECRET_COLLECTION_DEFAULT,
            "Crypto Messenger",
            value.get(),
            nullptr,
            &raw_error,
            "profile",
            profile_.c_str(),
            "chat",
            id.c_str(),
            static_cast<const char*>(nullptr)
        )
    };

    const SecretError error { raw_error, g_error_free };
    if (!saved || error)
    {
        return std::unexpected(ServerError { ServerErrorKind::KeyExchange, "Could not save the chat key in the system keyring" });
    }
    return {};
}

auto SecretServiceKeyStore::erase(shd::ChatId chat)
    -> ServerResult<void>
{
    const auto id { std::to_string(chat.value()) };
    GError* raw_error {};
    secret_password_clear_sync(
        &schema,
        nullptr,
        &raw_error,
        "profile",
        profile_.c_str(),
        "chat",
        id.c_str(),
        static_cast<const char*>(nullptr)
    );

    const SecretError error { raw_error, g_error_free };
    if (error)
    {
        return std::unexpected(ServerError { ServerErrorKind::KeyExchange, "Could not remove the chat key from the system keyring" });
    }

    return {};
}

} // namespace client::adapters::driven
