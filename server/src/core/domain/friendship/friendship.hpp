#ifndef SERVER_DOMAIN_FRIENDSHIP_FRIENDSHIP_HPP
#define SERVER_DOMAIN_FRIENDSHIP_FRIENDSHIP_HPP

#include "shared/ids.hpp"
#include <expected>
#include <optional>

namespace server::domain
{

enum class FriendshipError : std::uint8_t
{
    InvalidTransition,
    ReceiverIsSender,
    ReceiverIsNotRecipient,
    InvalidBlocker,
    UnrelatedCaller,
};

class Friendship final
{
public:
    enum class Status : std::uint8_t
    {
        Pending,
        Accepted,
        Declined,
        Blocked,
    };

    [[nodiscard]] static auto status_from_string(std::string_view status)
        -> std::optional<Status>;

    [[nodiscard]] static auto status_to_sv(Status status)
        -> std::string_view;

private:
    std::optional<shd::FriendshipId> id_;
    shd::UserId sender_;
    shd::UserId receiver_;
    std::optional<shd::UserId> blocker_;
    Status status_;

    constexpr explicit Friendship(
        std::optional<shd::FriendshipId> id,
        shd::UserId sender,
        shd::UserId receiver,
        std::optional<shd::UserId> blocker,
        Status status
    )
        : id_(id)
        , sender_(sender)
        , receiver_(receiver)
        , blocker_(blocker)
        , status_(status)
    {}

    [[nodiscard]]
    constexpr auto transition_to(
        Status next
    )
        -> std::expected<bool, FriendshipError>
    {
        const bool allowed = [&]() noexcept -> bool
        {
            switch (status_)
            {
            case Status::Pending:
                return next == Status::Accepted
                    || next == Status::Declined
                    || next == Status::Blocked;
            case Status::Accepted:
                return next == Status::Blocked;
            case Status::Declined:
                return next == Status::Blocked;
            case Status::Blocked:
                return next == Status::Pending;
            }
            return false;
        }();
        if (!allowed)
        {
            return std::unexpected(FriendshipError::InvalidTransition);
        }

        status_ = next;
        return true;
    }

public:
    [[nodiscard]]
    static constexpr auto create(
        shd::UserId sender,
        shd::UserId receiver
    )
        -> std::expected<Friendship, FriendshipError>
    {
        if (auto res { check_invariants(sender, receiver) }; !res)
        {
            return std::unexpected(res.error());
        }

        return Friendship(std::nullopt, sender, receiver, std::nullopt, Status::Pending);
    }

    [[nodiscard]]
    static constexpr auto restore(
        shd::FriendshipId id,
        shd::UserId sender,
        shd::UserId receiver,
        std::optional<shd::UserId> blocker,
        Status status
    )
        -> Friendship
    {
        return Friendship(id, sender, receiver, blocker, status);
    }

public:
    [[nodiscard]]
    constexpr auto accept(shd::UserId receiver)
        -> std::expected<bool, FriendshipError>
    {
        if (receiver != receiver_)
        {
            return std::unexpected(FriendshipError::ReceiverIsNotRecipient);
        }

        return transition_to(Status::Accepted);
    }

    [[nodiscard]]
    constexpr auto decline(shd::UserId receiver)
        -> std::expected<bool, FriendshipError>
    {
        if (receiver != receiver_)
        {
            return std::unexpected(FriendshipError::ReceiverIsNotRecipient);
        }

        return transition_to(Status::Declined);
    }

    [[nodiscard]] constexpr auto block(shd::UserId blocker)
        -> std::expected<bool, FriendshipError>
    {
        if (blocker != sender_ && blocker != receiver_)
        {
            return std::unexpected(FriendshipError::InvalidBlocker);
        }

        auto res { transition_to(Status::Blocked) };
        if (res)
        {
            blocker_ = blocker;
        }
        return res;
    }

    [[nodiscard]]
    constexpr auto unblock(shd::UserId blocker)
        -> std::expected<bool, FriendshipError>
    {
        if (status_ != Status::Blocked || blocker != blocker_)
        {
            return std::unexpected(FriendshipError::InvalidBlocker);
        }

        auto res { transition_to(Status::Pending) };
        if (!res)
        {
            return std::unexpected(res.error());
        }

        blocker_ = std::nullopt;
        return true;
    }

public:
    [[nodiscard]]
    constexpr auto id() const noexcept
        -> std::optional<shd::FriendshipId>
    {
        return id_;
    }

    [[nodiscard]]
    constexpr auto sender() const noexcept
        -> shd::UserId
    {
        return sender_;
    }

    [[nodiscard]]
    constexpr auto receiver() const noexcept
        -> shd::UserId
    {
        return receiver_;
    }

    [[nodiscard]]
    constexpr auto blocker() const noexcept
        -> std::optional<shd::UserId>
    {
        return blocker_;
    }

    [[nodiscard]]
    constexpr auto status() const noexcept
        -> Status
    {
        return status_;
    }

private:
    [[nodiscard]]
    static constexpr auto check_invariants(
        shd::UserId sender,
        shd::UserId receiver
    ) noexcept
        -> std::expected<bool, FriendshipError>
    {
        if (sender ==  receiver)
        {
            return std::unexpected(FriendshipError::ReceiverIsSender);
        }

        return true;
    }

};

} // namespace server::domain

#endif // SERVER_DOMAIN_FRIENDSHIP_FRIENDSHIP_HPP
