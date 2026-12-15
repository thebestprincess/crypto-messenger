#include "secret_chat_grpc_handler.hpp"

#include "adapters/driving/grpc/error_mapper.hpp"
#include "core/ports/dto/secret_chat_dtos.hpp"
#include "grpc_auth.hpp"
#include "secret_chat.pb.h"
#include "shared/dh_public_key.hpp"
#include "shared/ids.hpp"
#include <grpcpp/support/status.h>
#include <span>

namespace server::adapters::driving
{
namespace
{

namespace pb = ::messenger::secret_chat;

auto to_proto(domain::SecretChat::State value) noexcept -> pb::ChatState
{
    using enum domain::SecretChat::State;
    switch (value)
    {
    case Created: return pb::CHAT_STATE_CREATED;
    case Waiting_for_peer: return pb::CHAT_STATE_WAITING_FOR_PEER;
    case Active: return pb::CHAT_STATE_ACTIVE;
    case Closed: return pb::CHAT_STATE_CLOSED;
    }
    return pb::CHAT_STATE_UNSPECIFIED;
}

auto to_proto(shd::Algorithm value) noexcept -> pb::CipherAlgorithm
{
    using enum shd::Algorithm;
    switch (value)
    {
    case Camellia128: return pb::CIPHER_ALGORITHM_CAMELLIA128;
    case Camellia192: return pb::CIPHER_ALGORITHM_CAMELLIA192;
    case Camellia256: return pb::CIPHER_ALGORITHM_CAMELLIA256;
    case RC5_32_12_16: return pb::CIPHER_ALGORITHM_RC5_32_12_16;
    case RC5_32_20_16: return pb::CIPHER_ALGORITHM_RC5_32_20_16;
    case RC5_64_20_32: return pb::CIPHER_ALGORITHM_RC5_64_20_32;
    }
    return pb::CIPHER_ALGORITHM_UNSPECIFIED;
}

auto to_proto(shd::Mode value) noexcept -> pb::CipherMode
{
    using enum shd::Mode;
    switch (value)
    {
    case ECB: return pb::CIPHER_MODE_ECB;
    case CBC: return pb::CIPHER_MODE_CBC;
    case PCBC: return pb::CIPHER_MODE_PCBC;
    case CFB: return pb::CIPHER_MODE_CFB;
    case OFB: return pb::CIPHER_MODE_OFB;
    case CTR: return pb::CIPHER_MODE_CTR;
    case RandomDelta: return pb::CIPHER_MODE_RANDOM_DELTA;
    }
    return pb::CIPHER_MODE_UNSPECIFIED;
}

auto to_proto(shd::Padding value) noexcept -> pb::PaddingMode
{
    using enum shd::Padding;
    switch (value)
    {
    case None: return pb::PADDING_MODE_NONE;
    case Zeros: return pb::PADDING_MODE_ZEROS;
    case PKCS7: return pb::PADDING_MODE_PKCS7;
    case ANSI_X923: return pb::PADDING_MODE_ANSI_X923;
    case ISO_10126: return pb::PADDING_MODE_ISO_10126;
    }
    return pb::PADDING_MODE_UNSPECIFIED;
}

} // namespace


SecretChatGrpcHandler::SecretChatGrpcHandler(
    ports::driven::ISessionTokenService& token_service,
    ports::driving::ICreateChat& create_chat_uc,
    ports::driving::IConnectToChat& connect_to_chat_uc,
    ports::driving::ICloseChat& close_chat_uc,
    ports::driving::IGetMyChats& get_my_chats_uc,
    ports::driving::IDisconnectFromChat& disconnect_from_chat_uc
)
    : token_service_(token_service)
    , create_chat_uc_(create_chat_uc)
    , connect_to_chat_uc_(connect_to_chat_uc)
    , close_chat_uc_(close_chat_uc)
    , get_my_chats_uc_(get_my_chats_uc)
    , disconnect_from_chat_uc_(disconnect_from_chat_uc)
{}

auto SecretChatGrpcHandler::CreateChat(
    grpc::ServerContext* ctx,
    const messenger::secret_chat::CreateChatRequest* req,
    messenger::secret_chat::CreateChatResponse* resp
)
    -> grpc::Status
{
    const auto caller_id_res { authenticate(ctx, token_service_) };
    if (!caller_id_res)
    {
        return caller_id_res.error();
    }

    const auto peer_id_res { shd::UserId::create(req->peer_id()) };
    const auto& config = req->config();
    const ports::ChatConfig config_dto {
        .algorithm = static_cast<ports::CipherAlgorithm>(config.algorithm()),
        .mode = static_cast<ports::CipherMode>(config.mode()),
        .padding = static_cast<ports::PaddingMode>(config.padding())
    };

    const auto result { create_chat_uc_.execute({ *caller_id_res, *peer_id_res, req->name(), config_dto}) };
    if (!result)
    {
        return to_grpc_status(result.error());
    }

    resp->set_chat_id((*result).chat.value());
    return grpc::Status::OK;
}

auto SecretChatGrpcHandler::ConnectToChat(
    grpc::ServerContext* ctx,
    const messenger::secret_chat::ConnectToChatRequest* req,
    messenger::secret_chat::ConnectToChatResponse* resp
)
    -> grpc::Status
{
    const auto caller_id_res { authenticate(ctx, token_service_) };
    if (!caller_id_res)
    {
        return caller_id_res.error();
    }

    const auto chat_res { shd::ChatId::create(req->chat_id()) };
    if (!chat_res)
    {
        return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT, "Invalid chat_id");
    }

    const auto key_res { shd::DhPublicKey::create(std::as_bytes(std::span{ req->dh_public_key() })) };
    if (!key_res)
    {
        return grpc::Status(grpc::StatusCode::INVALID_ARGUMENT, "Invalid Diffie-Hellman public key");
    }

    auto res {
        connect_to_chat_uc_.execute({
            *caller_id_res,
            *chat_res,
             std::as_bytes(std::span{ req->dh_public_key() }) | std::ranges::to<std::vector<std::byte>>()
        })
    };
    if (!res)
    {
        return to_grpc_status(res.error());
    }

    const auto& dto_resp { *res };
    resp->set_state(static_cast<::messenger::secret_chat::ChatState>(dto_resp.state));

    if (const auto& key { dto_resp.peer_dh_public_key }; key)
    {
        resp->set_peer_dh_public_key(key->data(), key->size());
    }

    return grpc::Status::OK;
}

auto SecretChatGrpcHandler::CloseChat(
    grpc::ServerContext* ctx,
    const pb::CloseChatRequest* req,
    pb::CloseChatResponse* /*resp*/
)
    -> grpc::Status
{
    const auto caller { authenticate(ctx, token_service_) };
    if (!caller)
    {
        return caller.error();
    }

    const auto chat_id { shd::ChatId::create(req->chat_id()) };
    if (!chat_id)
    {
        return { grpc::StatusCode::INVALID_ARGUMENT, "Invalid chat_id" };
    }

    const auto result { close_chat_uc_.execute({ *caller, *chat_id }) };
    if (!result)
    {
        return to_grpc_status(result.error());
    }

    return grpc::Status::OK;
}

auto SecretChatGrpcHandler::GetMyChats(
    grpc::ServerContext* ctx,
    const pb::GetMyChatsRequest* /*req*/,
    pb::GetMyChatsResponse* resp
) -> grpc::Status
{
    const auto caller { authenticate(ctx, token_service_) };
    if (!caller)
    {
        return caller.error();
    }

    const auto result { get_my_chats_uc_.execute({ *caller }) };
    if (!result)
    {
        return to_grpc_status(result.error());
    }

    for (const auto& chat : result->chats)
    {
        const auto state { to_proto(chat.state) };
        const auto algorithm { to_proto(chat.config.algorithm()) };
        const auto mode { to_proto(chat.config.mode()) };
        const auto padding { to_proto(chat.config.pad()) };

        if (state == pb::CHAT_STATE_UNSPECIFIED
            || algorithm == pb::CIPHER_ALGORITHM_UNSPECIFIED
            || mode == pb::CIPHER_MODE_UNSPECIFIED
            || padding == pb::PADDING_MODE_UNSPECIFIED)
        {
            return { grpc::StatusCode::INTERNAL, "Invalid stored chat configuration" };
        }

        auto* item { resp->add_chats() };
        item->set_chat_id(chat.chat_id.value());
        item->set_peer_id(chat.peer_id.value());
        item->set_name(chat.name);
        item->set_state(state);

        auto* config { item->mutable_config() };
        config->set_algorithm(algorithm);
        config->set_mode(mode);
        config->set_padding(padding);
    }

    return grpc::Status::OK;
}

auto SecretChatGrpcHandler::DisconnectFromChat(
    grpc::ServerContext* ctx,
    const pb::DisconnectFromChatRequest* req,
    pb::DisconnectFromChatResponse* /*resp*/
)
    -> grpc::Status
{
    const auto caller { authenticate(ctx, token_service_) };
    if (!caller)
    {
        return caller.error();
    }

    const auto chat_id { shd::ChatId::create(req->chat_id()) };
    if (!chat_id)
    {
        return { grpc::StatusCode::INVALID_ARGUMENT, "Invalid chat_id" };
    }

    const auto result { disconnect_from_chat_uc_.execute({ *caller, *chat_id }) };
    if (!result)
    {
        return to_grpc_status(result.error());
    }

    return grpc::Status::OK;
}

} // namespace server::adapters::driving
