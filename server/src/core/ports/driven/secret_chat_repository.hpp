#ifndef SERVER_PORTS_DRIVEN_SECRET_CHAT_REPOSITORY_HPP
#define SERVER_PORTS_DRIVEN_SECRET_CHAT_REPOSITORY_HPP

#include "core/domain/secret_chat/secret_chat.hpp"
#include "core/domain/shared/errors.hpp"
#include "core/ports/dto/secret_chat_dtos.hpp"
#include "shared/ids.hpp"

#include <expected>
#include <optional>

namespace server::ports::driven
{

class ISecretChatRepository
{
public:
    virtual ~ISecretChatRepository() = default;

    [[nodiscard]]
    virtual auto save(const domain::SecretChat& chat)
        -> std::expected<shd::ChatId, domain::RepoError> = 0;

    [[nodiscard]]
    virtual auto find_by_id(shd::ChatId id) const
        -> std::expected<std::optional<domain::SecretChat>, domain::RepoError> = 0;

    [[nodiscard]]
    virtual auto update(
        const domain::SecretChat& chat,
        domain::SecretChat::State expected_state
    ) -> std::expected<void, domain::RepoError> = 0;

    [[nodiscard]]
    virtual auto find_summaries_for(shd::UserId caller) const
        -> std::expected<std::vector<ports::ChatSummaryDto>, domain::RepoError> = 0;
};

} // namespace server::ports::driven

#endif // SERVER_PORTS_DRIVEN_SECRET_CHAT_REPOSITORY_HPP
