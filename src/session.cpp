#include "session.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QPasswordDigestor>
#include <QRegularExpression>
#include <QSaveFile>
#include <QUuid>
#include <algorithm>
#include <set>
#include <tuple>

constexpr int lockSeconds = 30;

static QByteArray pinHash(const QString& pin, const QByteArray& salt) {
    return QPasswordDigestor::deriveKeyPbkdf2(QCryptographicHash::Sha256,
                                             pin.toUtf8(), salt, 100000, 32);
}

static bool validName(const QString& name) {
    static const QRegularExpression pattern(R"(^[\p{L}][\p{L} '-]{0,23}$)");
    return pattern.match(name).hasMatch();
}

int Session::createCard(const QString& name, const QString& pin) {
    int number = cards.isEmpty() ? 1001 : cards.lastKey() + 1;
    if (number > 9999 || !validName(name.simplified()) ||
        !QRegularExpression("^[0-9]{4}$").match(pin).hasMatch())
        return 0;

    Card& c = cards[number];
    c.name = name.simplified();
    c.salt = QUuid::createUuid().toRfc4122();
    c.pinHash = pinHash(pin, c.salt);
    return number;
}

int Session::secondsLeft(int number, qint64 now) const {
    return std::clamp<qint64>(card(number).blockedUntil - now, 0, lockSeconds);
}

bool Session::login(int number, const QString& pin, qint64 now) {
    if (!cards.contains(number) || secondsLeft(number, now) > 0)
        return false;

    Card& c = cards[number];
    c.blockedUntil = 0;
    if (pinHash(pin, c.salt) == c.pinHash) {
        c.failures = 0;
        return true;
    }
    if (++c.failures == maxAttempts) {
        c.failures = 0;
        c.blockedUntil = now + lockSeconds;
    }
    return false;
}

bool Session::perform(int number, const Operation& operation, int amount) {
    return cards.contains(number) && cards[number].account.apply(operation, amount);
}

bool Session::transfer(int from, int to, int amount) {
    if (from == to || !cards.contains(from) || !cards.contains(to))
        return false;

    // Списание пока выполняется на копии. При отказе получателя деньги останутся у отправителя.
    Client sender = card(from).account;
    if (!sender.apply(Withdrawal(), amount, to) ||
        !cards[to].account.apply(Deposit(), amount, from))
        return false;
    cards[from].account = std::move(sender);
    return true;
}

bool Session::save(const QString& path) const {
    QJsonObject data;
    for (int number : numbers()) {
        const Card& c = card(number);
        QJsonArray history;
        for (const Entry& entry : c.account.getHistory())
            history.append(QJsonObject{{"amount", entry.amount}, {"otherCard", entry.otherCard}});

        data[QString::number(number)] = QJsonObject{
            {"name", c.name}, {"salt", QString::fromLatin1(c.salt.toHex())},
            {"pinHash", QString::fromLatin1(c.pinHash.toHex())},
            {"history", history}, {"failures", c.failures}, {"blockedUntil", c.blockedUntil}
        };
    }

    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly))
        return false;
    QByteArray bytes = QJsonDocument(data).toJson(QJsonDocument::Compact);
    return file.write(bytes) == bytes.size() && file.commit();
}

bool Session::load(const QString& path) {
    QFile file(path);
    if (!file.exists())
        return true;
    if (!file.open(QIODevice::ReadOnly))
        return false;

    auto document = QJsonDocument::fromJson(file.readAll());
    Session loaded;
    if (file.error() != QFileDevice::NoError || !document.isObject() ||
        !loaded.readCards(document.object()))
        return false;
    cards.swap(loaded.cards);
    return true;
}

bool Session::readCards(const QJsonObject& data) {
    // В первой версии в файле были только два журнала без имён и ПИН-кодов.
    bool legacy = data.size() == 2 && data.contains("4027") && data.contains("4028") &&
                  !data["4027"].toObject().contains("name") && !data["4028"].toObject().contains("name");
    using Transfer = std::tuple<int, int, int>; // отправитель, получатель, сумма
    std::multiset<Transfer> sent, received;
    for (const QString& key : data.keys()) {
        int number = key.toInt();
        if (number < 1000 || number > 9999 || key != QString::number(number))
            return false;
        QJsonObject item = data[key].toObject();
        Card& c = cards[number];
        if (legacy) {
            c.name = number == 4027 ? "Данил" : "Катя";
            c.salt = QUuid::createUuid().toRfc4122();
            c.pinHash = pinHash(number == 4027 ? "1234" : "4321", c.salt);
        } else {
            c.name = item["name"].toString();
            c.salt = QByteArray::fromHex(item["salt"].toString().toLatin1());
            c.pinHash = QByteArray::fromHex(item["pinHash"].toString().toLatin1());
            if (!validName(c.name) || c.salt.size() != 16 || c.pinHash.size() != 32)
                return false;
        }
        c.failures = item["failures"].toInt(-1);
        c.blockedUntil = item["blockedUntil"].toInteger(-1);
        if (c.failures < 0 || c.failures >= maxAttempts || c.blockedUntil < 0 ||
            !item["history"].isArray())
            return false;

        for (const QJsonValue& value : item["history"].toArray()) {
            int delta = legacy ? value.toInt() : value["amount"].toInt();
            int other = legacy ? 0 : value["otherCard"].toInt(-1);
            if (delta < -100000 || delta > 100000 || !delta || other < 0 || other == number)
                return false;
            if (delta < 0) {
                if (!c.account.apply(Withdrawal(), -delta, other))
                    return false;
                if (other) sent.emplace(number, other, -delta);
            } else {
                if (!c.account.apply(Deposit(), delta, other))
                    return false;
                if (other) received.emplace(other, number, delta);
            }
        }
    }
    return sent == received;
}
