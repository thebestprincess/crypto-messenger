#ifndef CLIENT_CORE_APPLICATION_MESSAGING_SUBSCRIBE_EVENTS_USE_CASE_HPP
#define CLIENT_CORE_APPLICATION_MESSAGING_SUBSCRIBE_EVENTS_USE_CASE_HPP

#include "core/ports/driving/event_stream.hpp"
#include "core/ports/driving/chat_key_exchange.hpp"

namespace client::ports::driven
{
class ISubscribeEvents;
class IAckFragment;
class ITransferControl;
}

namespace client::app
{

class LocalChatSync;
class ReceiveMessageUseCase;

class SubscribeEventsUseCase final : public ports::driving::ISubscribeEvents
{
public:
    SubscribeEventsUseCase(
        ports::driven::ISubscribeEvents& remote,
        LocalChatSync& chats,
        ports::driving::IChatKeyExchange& keys,
        ReceiveMessageUseCase& receive,
        ports::driven::IAckFragment& ack,
        ports::driven::ITransferControl& transfers
    );

    [[nodiscard]]
    auto execute(
        const shd::SessionToken& token,
        ports::EventCallbacks callbacks
    ) -> ports::ServerResult<std::unique_ptr<ports::IEventSubscription>> override;

private:
    ports::driven::ISubscribeEvents& remote_;
    LocalChatSync& chats_;
    ports::driving::IChatKeyExchange& keys_;
    ReceiveMessageUseCase& receive_;
    ports::driven::IAckFragment& ack_;
    ports::driven::ITransferControl& transfers_;
};

} // namespace client::app

#endif // CLIENT_CORE_APPLICATION_MESSAGING_SUBSCRIBE_EVENTS_USE_CASE_HPP
