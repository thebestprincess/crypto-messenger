#pragma once

#include "message.pb.h"
#include "shared/encrypted_fragment.hpp"

namespace server::adapters
{

inline auto encode_fragment(const shd::EncryptedFragment& fragment)
    -> messenger::messaging::IncomingFragmentEvent
{
    namespace pb = messenger::messaging;
    pb::IncomingFragmentEvent incoming;
    incoming.set_sender_id(fragment.sender_id().value());
    incoming.set_accepted_at_unix_us(fragment.timestamp().to_epoch_us());

    auto* payload { incoming.mutable_fragment() };
    payload->set_chat_id(fragment.chat_id().value());
    payload->set_message_id(fragment.message_id().value());
    payload->set_chunk_index(fragment.chunk_index());
    payload->set_is_last_chunk(fragment.is_last_chunk());
    payload->set_payload_type(
        (fragment.payload_type() == shd::EncryptedFragment::PayloadType::Text)
            ? pb::PAYLOAD_TYPE_TEXT
            : pb::PAYLOAD_TYPE_FILE
    );

    if (const auto& iv { fragment.iv() }; iv)
    {
        const auto bytes { iv->bytes() };
        payload->set_iv(bytes.data(), bytes.size());
    }

    if (const auto& name { fragment.file_name() }; name)
    {
        payload->set_file_name(*name);
    }

    const auto ciphertext { fragment.payload() };
    payload->set_ciphertext(ciphertext.data(), ciphertext.size());
    if (const auto size { fragment.plaintext_size() })
    {
        payload->set_plaintext_size(*size);
    }

    return incoming;
}

} // namespace server::adapters
