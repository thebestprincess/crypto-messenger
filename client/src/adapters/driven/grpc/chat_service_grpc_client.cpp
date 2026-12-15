#include "chat_service_grpc_client.hpp"

#include "grpc_request.hpp"

#include <array>
#include <span>

namespace client::adapters::driven
{
namespace
{
namespace chat_rpc = ::messenger::secret_chat;

using ports::ServerResult;
using detail::call;
using detail::response_id;
using detail::completed;
using domain::ServerError;
using domain::ServerErrorKind;
using domain::LocalChat;

constexpr std::array algorithms
{
    std::pair{ shd::Algorithm::Camellia128, chat_rpc::CIPHER_ALGORITHM_CAMELLIA128 },
    std::pair{ shd::Algorithm::Camellia192, chat_rpc::CIPHER_ALGORITHM_CAMELLIA192 },
    std::pair{ shd::Algorithm::Camellia256, chat_rpc::CIPHER_ALGORITHM_CAMELLIA256 },
    std::pair{ shd::Algorithm::RC5_32_12_16, chat_rpc::CIPHER_ALGORITHM_RC5_32_12_16 },
    std::pair{ shd::Algorithm::RC5_32_20_16, chat_rpc::CIPHER_ALGORITHM_RC5_32_20_16 },
    std::pair{ shd::Algorithm::RC5_64_20_32, chat_rpc::CIPHER_ALGORITHM_RC5_64_20_32 },
};
constexpr std::array modes
{
    std::pair{ shd::Mode::ECB, chat_rpc::CIPHER_MODE_ECB },
    std::pair{ shd::Mode::CBC, chat_rpc::CIPHER_MODE_CBC },
    std::pair{ shd::Mode::PCBC, chat_rpc::CIPHER_MODE_PCBC },
    std::pair{ shd::Mode::CFB, chat_rpc::CIPHER_MODE_CFB },
    std::pair{ shd::Mode::OFB, chat_rpc::CIPHER_MODE_OFB },
    std::pair{ shd::Mode::CTR, chat_rpc::CIPHER_MODE_CTR },
    std::pair{ shd::Mode::RandomDelta, chat_rpc::CIPHER_MODE_RANDOM_DELTA },
};
constexpr std::array paddings
{
    std::pair{ shd::Padding::None, chat_rpc::PADDING_MODE_NONE },
    std::pair{ shd::Padding::Zeros, chat_rpc::PADDING_MODE_ZEROS },
    std::pair{ shd::Padding::PKCS7, chat_rpc::PADDING_MODE_PKCS7 },
    std::pair{ shd::Padding::ANSI_X923, chat_rpc::PADDING_MODE_ANSI_X923 },
    std::pair{ shd::Padding::ISO_10126, chat_rpc::PADDING_MODE_ISO_10126 },
};
constexpr std::array states
{
    std::pair{ LocalChat::State::Created, chat_rpc::CHAT_STATE_CREATED },
    std::pair{ LocalChat::State::Waiting_for_peer, chat_rpc::CHAT_STATE_WAITING_FOR_PEER },
    std::pair{ LocalChat::State::Active, chat_rpc::CHAT_STATE_ACTIVE },
    std::pair{ LocalChat::State::Closed, chat_rpc::CHAT_STATE_CLOSED },
};

template <
    typename Domain,
    typename Proto,
    std::size_t N
>
auto to_proto(
    Domain value,
    const std::array<std::pair<Domain, Proto>, N>& mapping
)
    -> std::optional<Proto>
{
    for (const auto& [local, wire] : mapping)
    {
        if (local == value)
        {
            return wire;
        }
    }

    return std::nullopt;
}

template <
    typename Domain,
    typename Proto,
    std::size_t N
>
auto from_proto(
    Proto value,
    const std::array<std::pair<Domain, Proto>, N>& mapping
)
    -> std::optional<Domain>
{
    for (const auto& [local, wire] : mapping)
    {
        if (wire == value)
        {
            return local;
        }
    }

    return std::nullopt;
}

auto decode_config(const chat_rpc::ChatConfig& config)
    -> ServerResult<shd::ChatConfig>
{
    const auto algorithm { from_proto(config.algorithm(), algorithms) };
    const auto mode { from_proto(config.mode(), modes) };
    const auto padding { from_proto(config.padding(), paddings) };
    if (algorithm && mode && padding)
    {
        if (const auto validated { shd::ChatConfig::create(*algorithm, *mode, *padding) }; validated)
        {
            return *validated;
        }
    }

    return std::unexpected(ServerError{ServerErrorKind::InvalidResponse, "Server returned an invalid chat config"});
}

} // namespace

SecretChatGrpcClient::SecretChatGrpcClient(
    const std::shared_ptr<grpc::Channel>& channel,
    std::chrono::milliseconds timeout
)
    : timeout_(timeout)
    , stub_(chat_rpc::SecretChatService::NewStub(channel))
{}

auto SecretChatGrpcClient::create_chat(
    const shd::SessionToken& token,
    const ports::CreateChatCommand& command
)
    -> ServerResult<shd::ChatId>
{
    const auto algorithm { to_proto(command.config.algorithm(), algorithms) };
    const auto mode { to_proto(command.config.mode(), modes) };
    const auto padding { to_proto(command.config.pad(), paddings) };
    if (!algorithm || !mode || !padding)
    {
        return std::unexpected(ServerError{ ServerErrorKind::InvalidRequest, "Invalid chat config" });
    }

    chat_rpc::CreateChatRequest request;
    request.set_peer_id(command.peer.value());
    request.set_name(command.name);
    auto& config { *request.mutable_config() };
    config.set_algorithm(*algorithm);
    config.set_mode(*mode);
    config.set_padding(*padding);

    auto response { call(timeout_, *stub_, &chat_rpc::SecretChatService::Stub::CreateChat, request, &token) };
    return std::move(response).and_then([](const chat_rpc::CreateChatResponse& result)
    {
        return response_id<shd::ChatId>(result.chat_id());
    });
}

auto SecretChatGrpcClient::connect_to_chat(
    const shd::SessionToken& token,
    const ports::ConnectToChatCommand& command
)
    -> ServerResult<ports::ChatConnection>
{
    chat_rpc::ConnectToChatRequest request;
    request.set_chat_id(command.chat.value());
    const auto key_bytes { command.dh_public_key.key() };
    request.set_dh_public_key(key_bytes.data(), key_bytes.size());

    const auto response { call(timeout_, *stub_, &chat_rpc::SecretChatService::Stub::ConnectToChat, request, &token) };
    if (!response)
    {
        return std::unexpected(response.error());
    }

    const auto state { from_proto(response->state(), states) };
    if (!state)
    {
        return std::unexpected(ServerError{ ServerErrorKind::InvalidResponse, "Server returned an invalid chat state" });
    }

    ports::ChatConnection connection { *state, std::nullopt };
    if (response->has_peer_dh_public_key())
    {
        auto key { shd::DhPublicKey::create(std::as_bytes(std::span{response->peer_dh_public_key()})) };
        if (!key)
        {
            return std::unexpected(ServerError{ ServerErrorKind::InvalidResponse, "Server returned an invalid DH public key" });
        }
        connection.peer_dh_public_key.emplace(std::move(*key));
    }

    return connection;
}

auto SecretChatGrpcClient::disconnect_from_chat(
    const shd::SessionToken& token,
    shd::ChatId chat
)
    -> ServerResult<void>
{
    chat_rpc::DisconnectFromChatRequest request;
    request.set_chat_id(chat.value());
    return completed(call(timeout_, *stub_, &chat_rpc::SecretChatService::Stub::DisconnectFromChat, request, &token));
}

auto SecretChatGrpcClient::close_chat(
    const shd::SessionToken& token,
    shd::ChatId chat
)
    -> ServerResult<void>
{
    chat_rpc::CloseChatRequest request;
    request.set_chat_id(chat.value());
    return completed(call(timeout_, *stub_, &chat_rpc::SecretChatService::Stub::CloseChat, request, &token));
}

auto SecretChatGrpcClient::get_my_chats(const shd::SessionToken& token)
    -> ServerResult<std::vector<ports::ChatSummary>>
{
    const auto response {
        call(
            timeout_,
            *stub_,
            &chat_rpc::SecretChatService::Stub::GetMyChats,
            chat_rpc::GetMyChatsRequest{}, &token
        )
    };
    if (!response)
    {
        return std::unexpected(response.error());
    }

    std::vector<ports::ChatSummary> chats;
    for (const auto& item : response->chats())
    {
        const auto id { shd::ChatId::create(item.chat_id()) };
        const auto peer { shd::UserId::create(item.peer_id()) };
        const auto state { from_proto(item.state(), states) };
        const auto config { decode_config(item.config()) };
        if (!id || !peer || !state || !config)
        {
            return std::unexpected(ServerError{ServerErrorKind::InvalidResponse, "Server returned an invalid chat summary"});
        }
        chats.push_back({*id, *peer, item.name(), *state, *config});
    }
    return chats;
}

} // namespace client::adapters::driven
