#pragma once

#include "shared/ids.hpp"
#include "core/domain/secret_chat/secret_chat.hpp"
#include "shared/chat_config.hpp"

#include <cstdint>

namespace server::ports
{

enum class CipherAlgorithm
{
    CIPHER_ALGORITHM_UNSPECIFIED = 0,
    CIPHER_ALGORITHM_CAMELLIA128 = 1,
    CIPHER_ALGORITHM_CAMELLIA192 = 2,
    CIPHER_ALGORITHM_CAMELLIA256 = 3,
    CIPHER_ALGORITHM_RC5_32_12_16 = 4,
    CIPHER_ALGORITHM_RC5_32_20_16 = 5,
    CIPHER_ALGORITHM_RC5_64_20_32 = 6,
};

enum class CipherMode
{
    CIPHER_MODE_UNSPECIFIED = 0,
    CIPHER_MODE_ECB = 1,
    CIPHER_MODE_CBC = 2,
    CIPHER_MODE_PCBC = 3,
    CIPHER_MODE_CFB = 4,
    CIPHER_MODE_OFB = 5,
    CIPHER_MODE_CTR = 6,
    CIPHER_MODE_RANDOM_DELTA = 7,
};

enum class PaddingMode
{
    PADDING_MODE_UNSPECIFIED = 0,
    PADDING_MODE_NONE = 1,
    PADDING_MODE_ZEROS = 2,
    PADDING_MODE_PKCS7 = 3,
    PADDING_MODE_ANSI_X923 = 4,
    PADDING_MODE_ISO_10126 = 5,
};

enum class ChatState : std::uint8_t
{
    CHAT_STATE_UNSPECIFIED = 0,
    CHAT_STATE_CREATED = 1,
    CHAT_STATE_WAITING_FOR_PEER = 2,
    CHAT_STATE_ACTIVE = 3,
    CHAT_STATE_CLOSED = 4,
};

struct ChatConfig
{
    CipherAlgorithm algorithm;
    CipherMode mode;
    PaddingMode padding;
};

struct ChatSummary
{
    shd::ChatId chat_id;
    shd::UserId peer_id;
    std::string name;
    ChatState state;
    ChatConfig config;
};

struct ChatSummaryDto
{
    shd::ChatId chat_id;
    shd::UserId peer_id;
    std::string name;
    domain::SecretChat::State state;
    shd::ChatConfig config;
};
} // namespace server::ports
