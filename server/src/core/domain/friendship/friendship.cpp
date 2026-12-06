#include "friendship.hpp"

#include "magic_enum/magic_enum.hpp"

namespace server::domain
{

auto Friendship::status_from_string(std::string_view status)
    -> std::optional<Status>
{
    return magic_enum::enum_cast<Status>(status, magic_enum::case_insensitive);
}

auto Friendship::status_to_sv(Status status)
    -> std::string_view
{
    switch (status)
    {
        case Status::Accepted:
            return "accepted";
        case Status::Pending:
            return "pending";
        case Status::Blocked:
            return "blocked";
        case Status::Declined:
            return "declined";
    }
    std::unreachable();
}

} // namespace server::domain
