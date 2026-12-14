#ifndef CLIENT_APP_CHAT_LOCAL_CHAT_SYNC_HPP
#define CLIENT_APP_CHAT_LOCAL_CHAT_SYNC_HPP

#include "core/ports/driven/local_chat_repository.hpp"
#include "core/ports/driven/chat_service.hpp"

namespace client::app
{

class LocalChatSync final
{
public:
    LocalChatSync(ports::driven::IGetMyChats& remote, ports::driven::ILocalChatRepository& repository);

    [[nodiscard]] auto save(const domain::LocalChat& snapshot)
        -> ports::ServerResult<domain::LocalChat>;
    [[nodiscard]] auto refresh(const shd::SessionToken& token)
        -> ports::ServerResult<std::vector<ports::ChatSummary>>;
    [[nodiscard]]
    auto update_state(
        const shd::SessionToken& token,
        shd::ChatId id,
        domain::LocalChat::State state
    ) -> ports::ServerResult<domain::LocalChat::State>;

private:
    ports::driven::IGetMyChats& remote_;
    ports::driven::ILocalChatRepository& repository_;
};

} // namespace client::app

#endif // CLIENT_APP_CHAT_LOCAL_CHAT_SYNC_HPP
