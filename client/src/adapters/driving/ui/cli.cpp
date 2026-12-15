#include "cli.hpp"

#include <charconv>
#include <iostream>
#include <limits>
#include <print>
#include <string_view>
#include <utility>

namespace client::adapters::driving
{
namespace
{

using ports::driving::ChatUseCases;
using ports::driving::IChatSession;

void print_error(const domain::ServerError& error)
{
    if (error.remote_status)
    {
        std::println("gRPC Error [{}]: {}", *error.remote_status, error.message);
    }
    else
    {
        std::println("Error: {}", error.message);
    }
}

auto print_result(
    const ports::ServerResult<void>& result,
    std::string_view success
)
    -> void
{
    if (result)
    {
        std::println("{}", success);
    }
    else
    {
        print_error(result.error());
    }
}

template <typename Id>
auto read_id(std::string_view prompt)
    -> std::optional<Id>
{
    std::print("{}", prompt);
    std::string input;
    if (!(std::cin >> input))
    {
        return std::nullopt;
    }

    std::uint64_t value {};
    const auto* end { input.data() + input.size() };
    const auto [ptr, error] { std::from_chars(input.data(), end, value) };
    const auto id { Id::create(value) };
    if (error != std::errc{} || ptr != end || !id)
    {
        std::println("Invalid ID");
        return std::nullopt;
    }
    return *id;
}

auto state_name(domain::LocalChat::State state)
    -> std::string_view
{
    using enum domain::LocalChat::State;
    switch (state)
    {
    case Created: return "CHAT_STATE_CREATED";
    case Waiting_for_peer: return "CHAT_STATE_WAITING_FOR_PEER";
    case Active: return "CHAT_STATE_ACTIVE";
    case Closed: return "CHAT_STATE_CLOSED";
    }
    std::unreachable();
}

auto print_menu(bool logged_in)
    -> void
{
    std::println("\n--- MENU (logged_in={}) ---", logged_in);
    std::println(
        "1. Register\n"
        "2. Login\n"
        "3. Send friend request\n"
        "4. List pending requests\n"
        "5. Accept friend request\n"
        "6. List friends\n"
        "7. Create secret chat\n"
        "8. List my chats\n"
        "9. Connect to chat\n"
        "10. Disconnect from chat\n"
        "11. Close chat\n"
        "12. Decline friend request\n"
        "13. Remove friend\n"
        "14. Unblock friend\n"
        "15. Send text\n"
        "16. Send file\n"
        "0. Exit"
    );
    std::print("> ");
}

void handle_event(const ports::ServerEvent& event)
{
    if (const auto* joined { std::get_if<ports::PeerJoined>(&event) })
    {
        std::println("\n[PeerJoined] chat_id={}, session key ready", joined->chat);
    }
    else if (const auto* closed { std::get_if<ports::ChatClosed>(&event) })
    {
        std::println("\n[ChatClosed] chat_id={}", closed->chat);
    }
}

void show_message(const domain::LocalMessage& message)
{
    if (const auto* text { std::get_if<std::string>(&message.payload()) })
    {
        std::println("\n[Chat {}] {}: {}", message.chat(), message.sender(), *text);
        return;
    }
    const auto& path { std::get<std::filesystem::path>(message.payload()) };
    std::println("\n[Chat {}] File from {} saved to {}", message.chat(), message.sender(), path.string());
}

template <typename Command>
auto read_credentials()
    -> std::optional<Command>
{
    Command command;
    std::print("Login: ");
    if (!(std::cin >> command.login))
    {
        return std::nullopt;
    }
    std::print("Password: ");
    if (!(std::cin >> command.password))
    {
        return std::nullopt;
    }
    return command;
}

auto register_user(const CliUseCases& use_cases)
    -> void
{
    const auto command { read_credentials<ports::RegisterCommand>() };
    if (!command)
    {
        return;
    }

    const auto result { use_cases.register_user.execute(*command) };
    if (result)
    {
        std::println("Registered! user_id = {}", *result);
    }
    else
    {
        print_error(result.error());
    }
}

using Subscription = std::unique_ptr<ports::IEventSubscription>;

auto login_user(
    const CliUseCases& use_cases,
    std::optional<shd::SessionToken>& token,
    std::unique_ptr<IChatSession>& chat_session,
    Subscription& subscription
)
    -> void
{
    const auto command { read_credentials<ports::LoginCommand>() };
    if (!command)
    {
        return;
    }
    auto result { use_cases.login_user.execute(*command) };
    if (!result)
    {
        print_error(result.error());
        return;
    }

    auto profile { use_cases.open_chat_session(command->login) };
    if (!profile)
    {
        print_error(profile.error());
        return;
    }

    subscription.reset();
    chat_session = std::move(*profile);
    const auto& session { token.emplace(std::move(*result)) };
    const auto chats { chat_session->chat_use_cases() };
    auto stream { chats.subscribe_events.execute(session, {handle_event, print_error, show_message}) };
    if (stream)
    {
        subscription = std::move(*stream);
        std::println("Logged in. Event stream ready.");
    }
    else
    {
        std::println("Logged in. Event stream could not be opened.");
        print_error(stream.error());
    }

    if (const auto synced { chats.get_my_chats.execute(session) }; !synced)
    {
        print_error(synced.error());
    }
}

auto list_pending(
    const CliUseCases& use_cases,
    const shd::SessionToken& token
)
    -> void
{
    const auto requests { use_cases.get_pending_requests.execute(token) };
    if (!requests)
    {
        print_error(requests.error());
        return;
    }

    std::println("Pending requests ({}):", requests->size());
    for (const auto& item : *requests)
    {
        std::println("  friendship_id={}, from={} (id={})", item.friendship_id, item.sender_login, item.sender_id);
    }
}

auto list_friends(
    const CliUseCases& use_cases,
    const shd::SessionToken& token
)
    -> void
{
    const auto friends { use_cases.get_friends.execute(token) };
    if (!friends)
    {
        print_error(friends.error());
        return;
    }

    std::println("Friends ({}):", friends->size());
    for (const auto& item : *friends)
    {
        std::println("  {} (id={})", item.login, item.user_id);
    }
}

auto list_chats(
    const ChatUseCases& use_cases,
    const shd::SessionToken& token
)
    -> void
{
    const auto chats { use_cases.get_my_chats.execute(token) };
    if (!chats)
    {
        print_error(chats.error());
        return;
    }

    std::println("Chats ({})", chats->size());
    for (const auto& item : *chats)
    {
        std::println("{}: {} (peer={}, state={}, unread={})",
            item.chat, item.name, item.peer, state_name(item.state), item.unread_count);
    }
}

auto read_chat_config()
    -> std::optional<shd::ChatConfig>
{
    std::print("Algorithm (default rc5_32_12_16)");
    for (const auto algorithm : magic_enum::enum_values<shd::Algorithm>())
    {
        std::print(" {}", shd::algorithm_to_sv(algorithm));
    }
    std::print("\n> ");
    std::string input;
    if (!std::getline(std::cin, input))
    {
        return std::nullopt;
    }
    const auto algorithm { shd::algorithm_from_string(input.empty() ? "rc5_32_12_16" : input) };
    if (!algorithm)
    {
        std::println("Unknown encryption algorithm");
        return std::nullopt;
    }

    std::print("Mode (default cbc)");
    for (const auto mode : magic_enum::enum_values<shd::Mode>())
    {
        std::print(" {}", shd::mode_to_sv(mode));
    }
    std::print("\n> ");
    if (!std::getline(std::cin, input))
    {
        return std::nullopt;
    }
    const auto mode { shd::mode_from_string(input.empty() ? "cbc" : input) };
    if (!mode)
    {
        std::println("Unknown encryption mode");
        return std::nullopt;
    }

    const auto available { shd::allowed_paddings(*mode) };
    auto padding { shd::Padding::None };
    if (available.size() > 1)
    {
        std::print("Padding (default pkcs7)");
        for (const auto value : available)
        {
            std::print(" {}", shd::padding_to_sv(value));
        }
        std::print("\n> ");
        if (!std::getline(std::cin, input))
        {
            return std::nullopt;
        }
        const auto selected { shd::padding_from_string(input.empty() ? "pkcs7" : input) };
        if (!selected)
        {
            std::println("Unknown padding");
            return std::nullopt;
        }
        padding = *selected;
    }

    const auto config { shd::ChatConfig::create(*algorithm, *mode, padding) };
    if (!config)
    {
        std::println("{}", shd::error_message(config.error()));
        return std::nullopt;
    }
    return *config;
}

auto create_chat(
    const ChatUseCases& use_cases,
    const shd::SessionToken& token
)
    -> void
{
    const auto peer { read_id<shd::UserId>("Peer user_id: ") };
    if (!peer)
    {
        return;
    }

    std::string name;
    std::print("Chat name: ");
    if (!std::getline(std::cin >> std::ws, name))
    {
        return;
    }

    const auto config { read_chat_config() };
    if (!config)
    {
        return;
    }
    const auto result { use_cases.create_chat.execute(token, {*peer, std::move(name), *config}) };
    if (result)
    {
        std::println("Created chat_id={}", *result);
    }
    else
    {
        print_error(result.error());
    }
}

auto connect_to_chat(
    const ChatUseCases& use_cases,
    const shd::SessionToken& token,
    shd::ChatId chat
)
    -> void
{
    const auto result { use_cases.connect_to_chat.execute(token, chat) };
    if (result)
    {
        std::println("State={}, session key ready={}", state_name(result->state), result->key_ready);
    }
    else
    {
        print_error(result.error());
    }
}

auto handle_friend_command(
    const CliUseCases& use_cases,
    const shd::SessionToken& token,
    int command
)
    -> void
{
    if (command == 5 || command == 12)
    {
        const auto id { read_id<shd::FriendshipId>("friendship_id: ") };
        if (id)
        {
            if (command == 5)
            {
                print_result(use_cases.accept_request.execute(token, *id), "Accepted!");
            }
            else
            {
                print_result(use_cases.decline_request.execute(token, *id), "Declined");
            }
        }
        return;
    }

    const auto target { read_id<shd::UserId>("Target user_id: ") };
    if (!target)
    {
        return;
    }

    switch (command)
    {
    case 3:
    {
        const auto result { use_cases.send_request.execute(token, *target) };
        if (result)
        {
            std::println("Request sent! friendship_id = {}", *result);
        }
        else
        {
            print_error(result.error());
        }
        break;
    }
    case 13:
        print_result(use_cases.remove_friend.execute(token, *target), "Removed");
        break;
    case 14:
        print_result(use_cases.unblock_friend.execute(token, *target), "Unblocked");
        break;
    }
}

void send_message(const ChatUseCases& chats, const shd::SessionToken& token, shd::ChatId chat, bool file)
{
    std::println("{}", file ? "File path:" : "Message:");
    std::string input;
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    if (!std::getline(std::cin, input))
    {
        return;
    }

    using Payload = decltype(ports::driving::SendMessageCommand::payload);
    Payload payload { file
        ? Payload{std::filesystem::path{std::move(input)}}
        : Payload{domain::PlainText::create(std::move(input))} };
    const auto sent { chats.send_message.execute(token, {chat, std::move(payload)}) };
    if (sent)
    {
        std::println("Server accepted message {}", *sent);
    }
    else
    {
        print_error(sent.error());
    }
}

auto handle_chat_command(
    const CliUseCases& use_cases,
    const ChatUseCases& chats,
    const shd::SessionToken& token,
    int command
)
    -> void
{
    const auto chat { read_id<shd::ChatId>("Chat id: ") };
    if (!chat)
    {
        return;
    }

    switch (command)
    {
    case 9:
        connect_to_chat(chats, token, *chat);
        break;
    case 10:
        print_result(use_cases.disconnect_from_chat.execute(token, *chat), "Disconnected");
        break;
    case 11:
        print_result(chats.close_chat.execute(token, *chat), "Closed");
        break;
    case 15:
    case 16:
        send_message(chats, token, *chat, command == 16);
        break;
    }
}

} // namespace

auto run_cli(const CliUseCases& use_cases)
    -> int
{
    std::optional<shd::SessionToken> token;
    std::unique_ptr<IChatSession> chat_session;
    Subscription subscription;

    while (std::cin)
    {
        print_menu(token.has_value());

        int command {};
        if (!(std::cin >> command) || command == 0)
        {
            break;
        }

        if (command == 1)
        {
            register_user(use_cases);
        }
        else if (command == 2)
        {
            login_user(use_cases, token, chat_session, subscription);
        }
        else if (command < 3 || command > 16)
        {
            std::println("Unknown command");
        }
        else if (!token)
        {
            std::println("Log in first");
        }
        else
        {
            switch (command)
            {
            case 4: list_pending(use_cases, *token); break;
            case 6: list_friends(use_cases, *token); break;
            case 7: create_chat(chat_session->chat_use_cases(), *token); break;
            case 8: list_chats(chat_session->chat_use_cases(), *token); break;
            case 9:
            case 10:
            case 11:
            case 15:
            case 16:
                handle_chat_command(use_cases, chat_session->chat_use_cases(), *token, command);
                break;
            default:
                handle_friend_command(use_cases, *token, command);
                break;
            }
        }
    }
    return 0;
}

} // namespace client::adapters::driving
