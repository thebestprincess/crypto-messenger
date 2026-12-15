#pragma once

#include "client_use_cases.hpp"

#include <QObject>
#include <QSet>
#include <QThread>
#include <QUrl>
#include <QVariant>

#include <thread>

namespace client::adapters::driving
{

class QuickClient final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString profile READ profile NOTIFY accountChanged)
    Q_PROPERTY(bool authenticating READ authenticating NOTIFY accountChanged)
    Q_PROPERTY(QString feedback READ feedback NOTIFY feedbackChanged)
    Q_PROPERTY(bool feedbackError READ feedbackError NOTIFY feedbackChanged)
    Q_PROPERTY(QVariantList chats READ chats NOTIFY chatsChanged)
    Q_PROPERTY(QVariantList contacts READ contacts NOTIFY contactsChanged)
    Q_PROPERTY(QVariantList requests READ requests NOTIFY contactsChanged)
    Q_PROPERTY(QString chatId READ chatId NOTIFY selectedChanged)
    Q_PROPERTY(QVariantMap selected READ selected NOTIFY selectedChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY selectedChanged)
    Q_PROPERTY(bool keyReady READ keyReady NOTIFY selectedChanged)
    Q_PROPERTY(QVariantList messages READ messages NOTIFY messagesChanged)
    Q_PROPERTY(QVariantList transfers READ transfers NOTIFY transfersChanged)
    Q_PROPERTY(bool sending READ sending NOTIFY transfersChanged)
    Q_PROPERTY(QVariantList algorithms READ algorithms CONSTANT)
    Q_PROPERTY(QVariantList modes READ modes CONSTANT)

public:
    explicit QuickClient(const ClientUseCases& use_cases, QObject* parent = nullptr);
    ~QuickClient() override;

    [[nodiscard]] auto profile() const -> QString { return profile_; }
    [[nodiscard]] auto authenticating() const -> bool { return authenticating_; }
    [[nodiscard]] auto feedback() const -> QString { return feedback_; }
    [[nodiscard]] auto feedbackError() const -> bool { return feedback_error_; }
    [[nodiscard]] auto chats() const -> QVariantList { return chats_; }
    [[nodiscard]] auto contacts() const -> QVariantList { return contacts_; }
    [[nodiscard]] auto requests() const -> QVariantList { return requests_; }
    [[nodiscard]] auto chatId() const -> QString { return chat_id_; }
    [[nodiscard]] auto selected() const -> QVariantMap;
    [[nodiscard]] auto connected() const -> bool { return connected_.contains(chat_id_); }
    [[nodiscard]] auto keyReady() const -> bool { return ready_.contains(chat_id_); }
    [[nodiscard]] auto messages() const -> QVariantList { return messages_; }
    [[nodiscard]] auto transfers() const -> QVariantList { return transfers_; }
    [[nodiscard]] auto sending() const -> bool { return sending_; }
    [[nodiscard]] auto algorithms() const -> QVariantList;
    [[nodiscard]] auto modes() const -> QVariantList;

    Q_INVOKABLE QVariantList paddings(const QString& mode) const;
    Q_INVOKABLE void authenticate(const QString& login, const QString& password, bool registration);
    Q_INVOKABLE void logout();
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void selectChat(const QString& id);
    Q_INVOKABLE void setHistoryVisible(bool visible);
    Q_INVOKABLE void createChat(const QString& peer, const QString& name, const QString& algorithm,
                                const QString& mode, const QString& padding);
    Q_INVOKABLE void connectChat();
    Q_INVOKABLE void disconnectChat();
    Q_INVOKABLE void closeChat();
    Q_INVOKABLE void sendRequest(const QString& user);
    Q_INVOKABLE void respondToRequest(const QString& id, bool accept);
    Q_INVOKABLE void removeContact(const QString& user);
    Q_INVOKABLE void sendText(const QString& text);
    Q_INVOKABLE void sendFile(const QUrl& path);
    Q_INVOKABLE void cancelTransfer(const QString& message, const QString& sender, bool incoming);
    Q_INVOKABLE void saveAttachment(const QUrl& source, const QUrl& destination);

signals:
    void accountChanged();
    void feedbackChanged();
    void chatsChanged();
    void contactsChanged();
    void selectedChanged();
    void messagesChanged();
    void transfersChanged();

private:
    struct Session;

    void submit(std::function<void()> operation);
    void publish(std::uint64_t generation, std::function<void()> update);
    void report(std::uint64_t generation, const domain::ServerError& error);
    void set_feedback(QString text, bool error = false);
    void refresh_chats(const Session& session);
    void refresh_contacts(const Session& session);
    void load_history(const Session& session, shd::ChatId chat, bool mark_read);
    void apply_event(const ports::ServerEvent& event);
    void apply_progress(const ports::FileProgress& progress);
    void finish_transfer(const QString& chat, const QString& message, const QString& sender,
                         const QString& status, bool incoming);
    void send_payload(ports::driving::SendMessageCommand command);
    void stop_session();

    const ClientUseCases& use_cases_;
    QThread thread_;
    QObject* worker_;
    std::shared_ptr<Session> session_;
    std::jthread send_worker_;
    std::uint64_t generation_ {};

    QString profile_;
    QString feedback_;
    QString chat_id_;
    bool authenticating_ {};
    bool feedback_error_ {};
    bool sending_ {};
    bool history_visible_ {};
    QVariantList chats_;
    QVariantList contacts_;
    QVariantList requests_;
    QVariantList messages_;
    QVariantList transfers_;
    QSet<QString> connected_;
    QSet<QString> ready_;
};

} // namespace client::adapters::driving
