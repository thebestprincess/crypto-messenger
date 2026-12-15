#include "create_chat_use_case.hpp"

#include "core/domain/friendship/friendship.hpp"
#include "core/domain/secret_chat/secret_chat.hpp"
#include "shared/chat_config.hpp"

namespace server::app
{
namespace
{

auto to_domain_chat_config(const ports::ChatConfig& config)
    -> std::expected<shd::ChatConfig, domain::ChatError>
{
    shd::Algorithm algorithm;
    switch (config.algorithm)
    {
        using enum ports::CipherAlgorithm;
        case CIPHER_ALGORITHM_CAMELLIA128: algorithm = shd::Algorithm::Camellia128; break;
        case CIPHER_ALGORITHM_CAMELLIA192: algorithm = shd::Algorithm::Camellia192; break;
        case CIPHER_ALGORITHM_CAMELLIA256: algorithm = shd::Algorithm::Camellia256; break;
        case CIPHER_ALGORITHM_RC5_32_12_16: algorithm = shd::Algorithm::RC5_32_12_16; break;
        case CIPHER_ALGORITHM_RC5_32_20_16: algorithm = shd::Algorithm::RC5_32_20_16; break;
        case CIPHER_ALGORITHM_RC5_64_20_32: algorithm = shd::Algorithm::RC5_64_20_32; break;
        case CIPHER_ALGORITHM_UNSPECIFIED:
        default:
            return std::unexpected(domain::ChatError::InvalidConfig);
    }

    shd::Mode mode;
    switch (config.mode)
    {
        using enum ports::CipherMode;
        case CIPHER_MODE_ECB: mode = shd::Mode::ECB; break;
        case CIPHER_MODE_CBC: mode = shd::Mode::CBC; break;
        case CIPHER_MODE_PCBC: mode = shd::Mode::PCBC; break;
        case CIPHER_MODE_CFB: mode = shd::Mode::CFB; break;
        case CIPHER_MODE_OFB: mode = shd::Mode::OFB; break;
        case CIPHER_MODE_CTR: mode = shd::Mode::CTR; break;
        case CIPHER_MODE_RANDOM_DELTA: mode = shd::Mode::RandomDelta; break;
        case CIPHER_MODE_UNSPECIFIED:
        default:
            return std::unexpected(domain::ChatError::InvalidConfig);
    }

    shd::Padding padding;
    switch (config.padding)
    {
        using enum ports::PaddingMode;
        case PADDING_MODE_NONE: padding = shd::Padding::None; break;
        case PADDING_MODE_ZEROS: padding = shd::Padding::Zeros; break;
        case PADDING_MODE_PKCS7: padding = shd::Padding::PKCS7; break;
        case PADDING_MODE_ANSI_X923: padding = shd::Padding::ANSI_X923; break;
        case PADDING_MODE_ISO_10126: padding = shd::Padding::ISO_10126; break;
        case PADDING_MODE_UNSPECIFIED:
        default:
            return std::unexpected(domain::ChatError::InvalidConfig);
    }

    auto result { shd::ChatConfig::create(algorithm, mode, padding) };
    if (!result)
    {
        return std::unexpected(domain::ChatError::InvalidConfig);
    }

    return *result;
}

} // namespace

CreateChatUseCase::CreateChatUseCase(
    ports::driven::IFriendshipRepository& friendship_repo,
    ports::driven::ISecretChatRepository& secret_chat_repo,
    ports::driven::ILogger& logger
)
    : friendship_repo_(friendship_repo)
    , secret_chat_repo_(secret_chat_repo)
    , logger_(logger)
{}

auto CreateChatUseCase::execute(const ports::driving::CreateChatRequest& cmd)
    -> std::expected<ports::driving::CreateChatResponse, domain::ChatError>
{
    const auto config_res { to_domain_chat_config(cmd.config) };
    if (!config_res)
    {
        return std::unexpected(config_res.error());
    }

    const auto chat_res {
        domain::SecretChat::create(cmd.name, cmd.caller, cmd.peer, *config_res)
    };

    if (!chat_res)
    {
        switch (chat_res.error())
        {
        case domain::SecretChatError::InvalidName:
            return std::unexpected(domain::ChatError::InvalidName);
        case domain::SecretChatError::SelfChatNotAllowed:
            return std::unexpected(domain::ChatError::SelfChatNotAllowed);
        default:
            logger_.error("Unexpected error while creating secret chat");
            return std::unexpected(domain::ChatError::InternalError);
        }
    }

    const auto friendship_res { friendship_repo_.find_between(cmd.caller, cmd.peer) };
    if (!friendship_res)
    {
        logger_.error(
            "Failed to read friendship for users {} and {}",
            cmd.caller.value(),
            cmd.peer.value()
        );
        return std::unexpected(domain::ChatError::InternalError);
    }

    const auto& friendship { *friendship_res };
    if (!friendship || friendship->status() != domain::Friendship::Status::Accepted)
    {
        return std::unexpected(domain::ChatError::PeerIsNotAnAcceptedContact);
    }

    const auto saved_id_res { secret_chat_repo_.save(*chat_res) };
    if (!saved_id_res)
    {
        logger_.error(
            "Failed to save secret chat for users {} and {}",
            cmd.caller.value(),
            cmd.peer.value()
        );
        return std::unexpected(domain::ChatError::InternalError);
    }

    return ports::driving::CreateChatResponse{ *saved_id_res };
}

} // namespace server::app
