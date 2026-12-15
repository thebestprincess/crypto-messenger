#include "quick_client.hpp"

#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QSaveFile>

#include <algorithm>
#include <array>
#include <utility>

namespace client::adapters::driving
{
namespace
{

template<typename Id>
auto read_id(const QString& text)
    -> std::optional<Id>
{
    bool valid {};
    const auto value { text.toULongLong(&valid) };
    const auto id { Id::create(value) };
    return valid && id ? std::optional{*id} : std::nullopt;
}

auto label(std::string_view text)
    -> QString
{
    return QString::fromUtf8(text.data(), static_cast<qsizetype>(text.size()));
}

auto choice(std::string_view key, QString title)
    -> QVariantMap
{
    return {{QStringLiteral("key"), label(key)}, {QStringLiteral("title"), std::move(title)}};
}

auto mode_label(shd::Mode mode) -> QString
{
    return mode == shd::Mode::RandomDelta
        ? QStringLiteral("Random Delta")
        : label(shd::mode_to_sv(mode)).toUpper();
}

auto chat_row(const ports::ChatSummary& chat)
    -> QVariantMap
{
    return {
        {QStringLiteral("id"), QString::number(chat.chat.value())},
        {QStringLiteral("peer"), QString::number(chat.peer.value())},
        {QStringLiteral("name"), QString::fromStdString(chat.name)},
        {QStringLiteral("state"), static_cast<int>(chat.state)},
        {QStringLiteral("unread"), QVariant::fromValue(chat.unread_count)},
        {QStringLiteral("mode"), mode_label(chat.config.mode())},
        {QStringLiteral("padding"), label(shd::padding_to_sv(chat.config.pad())).toUpper()},
        {QStringLiteral("algorithm"), label(shd::algorithm_to_sv(chat.config.algorithm())).toUpper()}
    };
}

auto message_row(const domain::LocalMessage& message)
    -> QVariantMap
{
    const auto timestamp { QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(message.sent_at().to_epoch_us() / 1000)) };
    QVariantMap row {
        {QStringLiteral("id"), QString::number(message.id().value())},
        {QStringLiteral("sender"), QString::number(message.sender().value())},
        {QStringLiteral("time"), timestamp.toLocalTime().toString(QStringLiteral("HH:mm"))},
        {QStringLiteral("outgoing"), message.direction() == domain::LocalMessage::Direction::Outgoing}
    };
    if (const auto* text { std::get_if<std::string>(&message.payload()) })
    {
        row.insert(QStringLiteral("text"), QString::fromStdString(*text));
        row.insert(QStringLiteral("file"), false);
        return row;
    }
    const auto path { QString::fromStdString(std::get<std::filesystem::path>(message.payload()).string()) };
    const auto name { QFileInfo{path}.fileName() };
    const auto suffix { QFileInfo{path}.suffix().toLower() };
    const QStringList images {QStringLiteral("png"), QStringLiteral("jpg"), QStringLiteral("jpeg"),
        QStringLiteral("gif"), QStringLiteral("webp"), QStringLiteral("bmp")};
    row.insert(QStringLiteral("file"), true);
    row.insert(QStringLiteral("name"), name);
    row.insert(QStringLiteral("url"), QUrl::fromLocalFile(path));
    row.insert(QStringLiteral("image"), images.contains(suffix));
    return row;
}

auto phase_label(ports::TransferPhase phase)
    -> QString
{
    switch (phase)
    {
    case ports::TransferPhase::Encrypting: return QStringLiteral("Шифрование");
    case ports::TransferPhase::Sending: return QStringLiteral("Отправка");
    case ports::TransferPhase::AwaitingDelivery: return QStringLiteral("Ожидаем подтверждения");
    case ports::TransferPhase::Receiving: return QStringLiteral("Получение");
    case ports::TransferPhase::Decrypting: return QStringLiteral("Расшифрование");
    case ports::TransferPhase::Failed: return QStringLiteral("Ошибка приёма");
    }
    std::unreachable();
}

auto matches_transfer(
    const QVariant& item,
    const QString& chat,
    const QString& message,
    const QString& sender,
    bool incoming
)
    -> bool
{
    const auto row { item.toMap() };
    return row.value(QStringLiteral("chat")).toString() == chat
        && row.value(QStringLiteral("message")).toString() == message
        && row.value(QStringLiteral("sender")).toString() == sender
        && row.value(QStringLiteral("incoming")).toBool() == incoming;
}

} // namespace

struct QuickClient::Session
{
    std::uint64_t generation;
    shd::SessionToken token;
    std::unique_ptr<ports::driving::IChatSession> profile;
    std::unique_ptr<ports::IEventSubscription> stream;
};

QuickClient::QuickClient(const ClientUseCases& use_cases, QObject* parent)
    : QObject(parent)
    , use_cases_(use_cases)
    , worker_(new QObject)
{
    worker_->moveToThread(&thread_);
    connect(&thread_, &QThread::finished, worker_, &QObject::deleteLater);
    thread_.start();
}

QuickClient::~QuickClient()
{
    QMetaObject::invokeMethod(worker_, [this] { stop_session(); }, Qt::BlockingQueuedConnection);
    thread_.quit();
    thread_.wait();
}

void QuickClient::submit(std::function<void()> operation)
{
    QMetaObject::invokeMethod(worker_, std::move(operation), Qt::QueuedConnection);
}

void QuickClient::publish(std::uint64_t generation, std::function<void()> update)
{
    QMetaObject::invokeMethod(this, [this, generation, update = std::move(update)]
    {
        if (generation_ == generation)
        {
            update();
        }
    }, Qt::QueuedConnection);
}

void QuickClient::report(std::uint64_t generation, const domain::ServerError& error)
{
    publish(generation, [this, error] { set_feedback(QString::fromStdString(error.message), true); });
}

void QuickClient::set_feedback(QString text, bool error)
{
    feedback_ = std::move(text);
    feedback_error_ = error;
    emit feedbackChanged();
}

auto QuickClient::selected() const
    -> QVariantMap
{
    for (const auto& chat : chats_)
    {
        const auto row { chat.toMap() };
        if (row.value(QStringLiteral("id")).toString() == chat_id_)
        {
            return row;
        }
    }
    return {};
}

auto QuickClient::algorithms() const
    -> QVariantList
{
    return {
        choice("rc5_32_12_16", QStringLiteral("RC5 · 32/12/16")),
        choice("rc5_32_20_16", QStringLiteral("RC5 · 32/20/16")),
        choice("rc5_64_20_32", QStringLiteral("RC5 · 64/20/32")),
        choice("camellia128", QStringLiteral("Camellia · 128")),
        choice("camellia192", QStringLiteral("Camellia · 192")),
        choice("camellia256", QStringLiteral("Camellia · 256"))
    };
}

auto QuickClient::modes() const
    -> QVariantList
{
    QVariantList result;
    for (const auto mode : magic_enum::enum_values<shd::Mode>())
    {
        result.append(choice(shd::mode_to_sv(mode), mode_label(mode)));
    }
    return result;
}

auto QuickClient::paddings(const QString& input) const
    -> QVariantList
{
    const auto mode { shd::mode_from_string(input.toStdString()) };
    QVariantList result;
    if (mode)
    {
        for (const auto padding : shd::allowed_paddings(*mode))
        {
            const auto key { shd::padding_to_sv(padding) };
            result.append(choice(key, padding == shd::Padding::None ? QStringLiteral("Без набивки") : label(key).toUpper()));
        }
    }
    return result;
}

void QuickClient::authenticate(const QString& login, const QString& password, bool registration)
{
    if (authenticating_ || login.isEmpty() || password.isEmpty())
    {
        return;
    }
    authenticating_ = true;
    emit accountChanged();
    const auto generation { ++generation_ };
    set_feedback({});
    submit([this, generation, login, password, registration]
    {
        const auto failed = [this, generation](const domain::ServerError& error)
        {
            report(generation, error);
            publish(generation, [this] { authenticating_ = false; emit accountChanged(); });
        };

        if (registration)
        {
            const auto registered { use_cases_.register_user.execute({login.toStdString(), password.toStdString()}) };
            if (!registered)
            {
                failed(registered.error());
                return;
            }
        }

        auto token { use_cases_.login_user.execute({login.toStdString(), password.toStdString()}) };
        if (!token)
        {
            failed(token.error());
            return;
        }

        auto profile { use_cases_.open_chat_session(login.toStdString()) };
        if (!profile)
        {
            failed(profile.error());
            return;
        }
        stop_session();
        session_ = std::make_shared<Session>(Session{generation, std::move(*token), std::move(*profile), {}});
        refresh_chats(*session_);
        refresh_contacts(*session_);
        const auto chats { session_->profile->chat_use_cases() };
        auto subscription { chats.subscribe_events.execute(session_->token, {
            .on_event = [this, generation](const auto& event)
            {
                publish(generation, [this, event] { apply_event(event); });
            },
            .on_error = [this, generation](const auto& error) { report(generation, error); },
            .on_message = [this, generation](const auto& message)
            {
                const auto chat { QString::number(message.chat().value()) };
                const auto id { QString::number(message.id().value()) };
                const auto sender { QString::number(message.sender().value()) };
                publish(generation, [this, chat, id, sender]
                {
                    finish_transfer(chat, id, sender, QStringLiteral("Получено"), true);
                    if (chat_id_ == chat)
                    {
                        selectChat(chat);
                    }
                    submit([this] { if (session_) refresh_chats(*session_); });
                });
            },
            .on_progress = [this, generation](const auto& progress)
            {
                publish(generation, [this, progress] { apply_progress(progress); });
            }
        }) };
        if (subscription)
        {
            session_->stream = std::move(*subscription);
        }
        else
        {
            report(generation, subscription.error());
        }
        publish(generation, [this, login]
        {
            profile_ = login;
            authenticating_ = false;
            emit accountChanged();
        });
    });
}

void QuickClient::stop_session()
{
    send_worker_.request_stop();
    if (send_worker_.joinable())
    {
        send_worker_.join();
    }
    session_.reset();
}

void QuickClient::logout()
{
    ++generation_;
    submit([this] { stop_session(); });
    profile_.clear();
    chat_id_.clear();
    chats_.clear();
    contacts_.clear();
    requests_.clear();
    messages_.clear();
    transfers_.clear();
    connected_.clear();
    ready_.clear();
    sending_ = false;
    authenticating_ = false;
    set_feedback({});
    emit accountChanged();
    emit chatsChanged();
    emit contactsChanged();
    emit selectedChanged();
    emit messagesChanged();
    emit transfersChanged();
}

void QuickClient::refresh_chats(const Session& session)
{
    const auto result { session.profile->chat_use_cases().get_my_chats.execute(session.token) };
    if (!result)
    {
        report(session.generation, result.error());
        return;
    }
    QVariantList rows;
    for (const auto& chat : *result)
    {
        rows.append(chat_row(chat));
    }
    publish(session.generation, [this, rows = std::move(rows)]
    {
        chats_ = rows;
        emit chatsChanged();
        emit selectedChanged();
    });
}

void QuickClient::refresh_contacts(const Session& session)
{
    const auto contacts { use_cases_.get_friends.execute(session.token) };
    const auto requests { use_cases_.get_pending_requests.execute(session.token) };
    if (!contacts)
    {
        report(session.generation, contacts.error());
    }
    if (!requests)
    {
        report(session.generation, requests.error());
    }

    QVariantList friends;
    QVariantList pending;
    if (contacts)
    {
        for (const auto& item : *contacts)
        {
            friends.append(QVariantMap{{QStringLiteral("id"), QString::number(item.user_id.value())},
                {QStringLiteral("name"), QString::fromStdString(item.login)}});
        }
    }
    if (requests)
    {
        for (const auto& item : *requests)
        {
            pending.append(QVariantMap{{QStringLiteral("id"), QString::number(item.friendship_id.value())},
                {QStringLiteral("name"), QString::fromStdString(item.sender_login)}});
        }
    }
    publish(session.generation, [this, friends = std::move(friends), pending = std::move(pending)]
    {
        contacts_ = friends;
        requests_ = pending;
        emit contactsChanged();
    });
}

void QuickClient::refresh()
{
    submit([this]
    {
        if (session_)
        {
            refresh_chats(*session_);
            refresh_contacts(*session_);
        }
    });
}

void QuickClient::load_history(const Session& session, shd::ChatId chat, bool mark_read)
{
    const auto result { session.profile->chat_use_cases().history.execute(chat, mark_read) };
    if (!result)
    {
        report(session.generation, result.error());
        return;
    }
    QVariantList rows;
    for (const auto& message : *result)
    {
        rows.append(message_row(message));
    }
    publish(session.generation, [this, id = QString::number(chat.value()), rows = std::move(rows), mark_read]
    {
        if (mark_read)
        {
            for (auto& item : chats_)
            {
                auto row { item.toMap() };
                if (row.value(QStringLiteral("id")).toString() == id
                    && row.value(QStringLiteral("unread")).toULongLong() != 0)
                {
                    row.insert(QStringLiteral("unread"), 0);
                    item = row;
                    emit chatsChanged();
                    break;
                }
            }
        }
        if (chat_id_ == id)
        {
            messages_ = rows;
            emit messagesChanged();
        }
    });
}

void QuickClient::selectChat(const QString& id)
{
    const auto chat { read_id<shd::ChatId>(id) };
    if (!chat)
    {
        return;
    }
    if (chat_id_ != id)
    {
        chat_id_ = id;
        messages_.clear();
        emit selectedChanged();
        emit messagesChanged();
    }
    submit([this, chat = *chat, mark_read = history_visible_]
    {
        if (session_) load_history(*session_, chat, mark_read);
    });
}

void QuickClient::setHistoryVisible(bool visible)
{
    if (history_visible_ == visible)
    {
        return;
    }
    history_visible_ = visible;
    if (visible && !chat_id_.isEmpty())
    {
        selectChat(chat_id_);
    }
}

void QuickClient::createChat(const QString& input, const QString& name, const QString& algorithm,
                             const QString& mode, const QString& padding)
{
    const auto peer { read_id<shd::UserId>(input) };
    const auto algo { shd::algorithm_from_string(algorithm.toStdString()) };
    const auto cipher_mode { shd::mode_from_string(mode.toStdString()) };
    const auto pad { shd::padding_from_string(padding.toStdString()) };
    if (!peer || name.trimmed().isEmpty() || !algo || !cipher_mode || !pad)
    {
        set_feedback(QStringLiteral("Укажите контакт, название и параметры чата"), true);
        return;
    }
    const auto config { shd::ChatConfig::create(*algo, *cipher_mode, *pad) };
    if (!config)
    {
        set_feedback(label(shd::error_message(config.error())), true);
        return;
    }
    submit([this, command = ports::CreateChatCommand{*peer, name.trimmed().toStdString(), *config}]
    {
        if (!session_) return;
        const auto result { session_->profile->chat_use_cases().create_chat.execute(session_->token, command) };
        if (!result)
        {
            report(session_->generation, result.error());
            return;
        }
        refresh_chats(*session_);
        publish(session_->generation, [this, id = QString::number(result->value())] { selectChat(id); });
    });
}

void QuickClient::connectChat()
{
    const auto chat { read_id<shd::ChatId>(chat_id_) };
    if (!chat) return;
    submit([this, chat = *chat]
    {
        if (!session_) return;
        const auto result { session_->profile->chat_use_cases().connect_to_chat.execute(session_->token, chat) };
        if (!result)
        {
            report(session_->generation, result.error());
            return;
        }
        refresh_chats(*session_);
        publish(session_->generation, [this, id = QString::number(chat.value()), ready = result->key_ready]
        {
            connected_.insert(id);
            if (ready) ready_.insert(id);
            emit selectedChanged();
        });
    });
}

void QuickClient::disconnectChat()
{
    const auto chat { read_id<shd::ChatId>(chat_id_) };
    if (!chat) return;
    submit([this, chat = *chat]
    {
        if (!session_) return;
        const auto result { use_cases_.disconnect_from_chat.execute(session_->token, chat) };
        if (!result)
        {
            report(session_->generation, result.error());
            return;
        }
        publish(session_->generation, [this, id = QString::number(chat.value())]
        {
            connected_.remove(id);
            emit selectedChanged();
        });
    });
}

void QuickClient::closeChat()
{
    const auto chat { read_id<shd::ChatId>(chat_id_) };
    if (!chat) return;
    submit([this, chat = *chat]
    {
        if (!session_) return;
        const auto result { session_->profile->chat_use_cases().close_chat.execute(session_->token, chat) };
        if (!result)
        {
            report(session_->generation, result.error());
            return;
        }
        publish(session_->generation, [this, chat] { apply_event(ports::ChatClosed{chat}); });
    });
}

void QuickClient::sendRequest(const QString& input)
{
    const auto user { read_id<shd::UserId>(input) };
    if (!user)
    {
        set_feedback(QStringLiteral("Введите числовой ID пользователя"), true);
        return;
    }
    submit([this, user = *user]
    {
        if (!session_) return;
        const auto result { use_cases_.send_request.execute(session_->token, user) };
        if (!result)
        {
            report(session_->generation, result.error());
        }
        else
        {
            publish(session_->generation, [this] { set_feedback(QStringLiteral("Запрос отправлен")); });
        }
    });
}

void QuickClient::respondToRequest(const QString& input, bool accept)
{
    const auto id { read_id<shd::FriendshipId>(input) };
    if (!id) return;
    submit([this, id = *id, accept]
    {
        if (!session_) return;
        const auto result { accept ? use_cases_.accept_request.execute(session_->token, id)
            : use_cases_.decline_request.execute(session_->token, id) };
        if (!result)
        {
            report(session_->generation, result.error());
            return;
        }
        refresh_contacts(*session_);
    });
}

void QuickClient::removeContact(const QString& input)
{
    const auto user { read_id<shd::UserId>(input) };
    if (!user) return;
    submit([this, user = *user]
    {
        if (!session_) return;
        const auto result { use_cases_.remove_friend.execute(session_->token, user) };
        if (!result)
        {
            report(session_->generation, result.error());
            return;
        }
        refresh_contacts(*session_);
    });
}

void QuickClient::apply_event(const ports::ServerEvent& event)
{
    if (const auto* joined { std::get_if<ports::PeerJoined>(&event) })
    {
        const auto id { QString::number(joined->chat.value()) };
        ready_.insert(id);
        emit selectedChanged();
    }
    else if (const auto* closed { std::get_if<ports::ChatClosed>(&event) })
    {
        const auto id { QString::number(closed->chat.value()) };
        ready_.remove(id);
        connected_.remove(id);
        for (auto& item : transfers_)
        {
            auto row { item.toMap() };
            if (row.value(QStringLiteral("chat")).toString() == id && row.value(QStringLiteral("active")).toBool())
            {
                row.insert(QStringLiteral("active"), false);
                row.insert(QStringLiteral("status"), QStringLiteral("Чат закрыт"));
                item = row;
            }
        }
        emit transfersChanged();
        emit selectedChanged();
    }
    else if (const auto* notice { std::get_if<shd::TransferCancelled>(&event) })
    {
        finish_transfer(QString::number(notice->transfer.chat.value()), QString::number(notice->transfer.message.value()),
            notice->by_sender ? QString::number(notice->transfer.sender.value()) : QString{},
            notice->disconnected ? QStringLiteral("Передача прервана: участник отключился")
                : notice->by_sender ? QStringLiteral("Отправка отменена") : QStringLiteral("Приём отменён"),
            notice->by_sender);
        return;
    }
    submit([this] { if (session_) refresh_chats(*session_); });
}

void QuickClient::apply_progress(const ports::FileProgress& progress)
{
    const auto chat { QString::number(progress.chat.value()) };
    const auto message { QString::number(progress.message.value()) };
    const auto sender { progress.sender ? QString::number(progress.sender->value()) : QString{} };
    const bool incoming { progress.sender.has_value() };
    const auto found { std::ranges::find_if(transfers_, [&](const QVariant& item)
    {
        return matches_transfer(item, chat, message, sender, incoming);
    }) };
    if (found != transfers_.end() && !found->toMap().value(QStringLiteral("active")).toBool())
    {
        return;
    }
    const QLocale locale { QLocale::Russian, QLocale::Russia };
    const auto size { locale.formattedDataSize(static_cast<qint64>(progress.processed)) };
    const auto details { progress.total
        ? QStringLiteral("%1 / %2").arg(size, locale.formattedDataSize(static_cast<qint64>(*progress.total))) : size };
    const auto value { progress.total && *progress.total != 0
        ? std::min(1.0, static_cast<double>(progress.processed) / static_cast<double>(*progress.total)) : 0.0 };
    const QVariantMap row {
        {QStringLiteral("chat"), chat},
        {QStringLiteral("message"), message},
        {QStringLiteral("sender"), sender},
        {QStringLiteral("incoming"), incoming},
        {QStringLiteral("name"), QString::fromStdString(progress.name)},
        {QStringLiteral("status"), phase_label(progress.phase)},
        {QStringLiteral("active"), progress.phase != ports::TransferPhase::Failed},
        {QStringLiteral("value"), value},
        {QStringLiteral("details"), details}
    };
    if (found == transfers_.end())
    {
        transfers_.append(row);
    }
    else
    {
        *found = row;
    }
    emit transfersChanged();
}

void QuickClient::finish_transfer(const QString& chat, const QString& message, const QString& sender,
                                   const QString& status, bool incoming)
{
    for (auto& item : transfers_)
    {
        if (!matches_transfer(item, chat, message, sender, incoming)) continue;
        auto row { item.toMap() };
        const auto previous { row.value(QStringLiteral("status")).toString() };
        if (previous == QStringLiteral("Приём отменён") || previous == QStringLiteral("Получено")
            || previous == QStringLiteral("Передача прервана: участник отключился"))
        {
            return;
        }
        row.insert(QStringLiteral("active"), false);
        row.insert(QStringLiteral("status"), status);
        if (status == QStringLiteral("Отправлено") || status == QStringLiteral("Получено"))
        {
            row.insert(QStringLiteral("value"), 1.0);
        }
        item = row;
        emit transfersChanged();
        return;
    }
}

void QuickClient::sendText(const QString& text)
{
    const auto chat { read_id<shd::ChatId>(chat_id_) };
    if (chat && !text.trimmed().isEmpty())
    {
        send_payload({*chat, domain::PlainText::create(text.toStdString())});
    }
}

void QuickClient::sendFile(const QUrl& path)
{
    const auto chat { read_id<shd::ChatId>(chat_id_) };
    if (chat && path.isLocalFile())
    {
        send_payload({*chat, std::filesystem::path{path.toLocalFile().toStdString()}});
    }
}

void QuickClient::send_payload(ports::driving::SendMessageCommand command)
{
    if (sending_ || !connected() || !keyReady())
    {
        return;
    }
    sending_ = true;
    emit transfersChanged();
    submit([this, command = std::move(command)]
    {
        if (!session_) return;
        if (send_worker_.joinable()) send_worker_.join();
        const auto context { session_ };
        send_worker_ = std::jthread([this, context, command](std::stop_token stop)
        {
            const auto generation { context->generation };
            QString transfer;
            const auto report_progress = [this, generation, &transfer](const ports::FileProgress& progress)
            {
                transfer = QString::number(progress.message.value());
                publish(generation, [this, progress] { apply_progress(progress); });
            };
            const auto result { context->profile->chat_use_cases().send_message.execute(
                context->token, command, {report_progress, stop}) };
            if (!result && result.error().kind != domain::ServerErrorKind::TransferCancelled)
            {
                report(generation, result.error());
            }
            const auto status { result ? QStringLiteral("Отправлено")
                : result.error().kind == domain::ServerErrorKind::TransferCancelled ? QStringLiteral("Передача отменена")
                                                                                   : QStringLiteral("Ошибка отправки") };
            publish(generation, [this, chat = QString::number(command.chat.value()), transfer, status]
            {
                sending_ = false;
                finish_transfer(chat, transfer, {}, status, false);
                if (chat_id_ == chat) selectChat(chat);
                emit transfersChanged();
            });
        });
    });
}

void QuickClient::cancelTransfer(const QString& message, const QString& sender, bool incoming)
{
    const auto chat { read_id<shd::ChatId>(chat_id_) };
    const auto id { read_id<shd::MessageId>(message) };
    const auto peer { read_id<shd::UserId>(sender) };
    if (!chat || !id || (incoming && !peer)) return;
    if (!incoming)
    {
        submit([this] { send_worker_.request_stop(); });
        return;
    }
    submit([this, id = shd::TransferId{*chat, *peer, *id}]
    {
        if (!session_) return;
        const auto cancelled { session_->profile->chat_use_cases().cancel_incoming.cancel_incoming(session_->token, id) };
        if (!cancelled)
        {
            report(session_->generation, cancelled.error());
            return;
        }
        publish(session_->generation, [this, id]
        {
            finish_transfer(QString::number(id.chat.value()), QString::number(id.message.value()),
                QString::number(id.sender.value()), QStringLiteral("Приём отменён"), true);
        });
    });
}

void QuickClient::saveAttachment(const QUrl& source, const QUrl& destination)
{
    if (!source.isLocalFile() || !destination.isLocalFile()) return;
    const auto generation { generation_ };
    submit([this, generation, source, destination]
    {
        QFile input{source.toLocalFile()};
        QSaveFile output{destination.toLocalFile()};
        const auto failure = [this, generation]
        {
            publish(generation, [this] { set_feedback(QStringLiteral("Не удалось сохранить файл"), true); });
        };
        if (!input.open(QIODevice::ReadOnly) || !output.open(QIODevice::WriteOnly))
        {
            failure();
            return;
        }
        std::array<char, 64UZ * 1024UZ> buffer;
        for (;;)
        {
            const auto count { input.read(buffer.data(), static_cast<qint64>(buffer.size())) };
            if (count == 0) break;
            if (count < 0 || output.write(buffer.data(), count) != count)
            {
                failure();
                return;
            }
        }
        if (!output.commit())
        {
            failure();
            return;
        }
        publish(generation, [this] { set_feedback(QStringLiteral("Файл сохранён")); });
    });
}

} // namespace client::adapters::driving
