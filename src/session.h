#pragma once

#include "client.h"
#include <QJsonObject>
#include <QMap>
#include <QString>

/// Данные карты и состояние входа.
struct Card {
    QString name;             ///< Имя владельца.
    QByteArray salt;          ///< Случайные данные для проверки ПИН-кода.
    QByteArray pinHash;       ///< Результат PBKDF2.
    int failures = 0;         ///< Число ошибок подряд.
    qint64 blockedUntil = 0;  ///< Время окончания блокировки в секундах Unix.
    Client account;           ///< Счёт карты.
};

/// Карты банкомата, переводы между ними и сохранение в файл.
class Session {
private:
    QMap<int, Card> cards;
    bool readCards(const QJsonObject& data);

public:
    /// Число ошибок подряд до блокировки.
    static constexpr int maxAttempts = 3;
    /// Номера карт в порядке выдачи.
    QList<int> numbers() const { return cards.keys(); }
    /// Сведения о существующей карте.
    const Card& card(int number) const { return cards.constFind(number).value(); }
    /// Выдаёт карту с нулевым балансом. При отказе возвращает 0.
    int createCard(const QString& name, const QString& pin);
    /// Время до разблокировки карты в секундах.
    int secondsLeft(int number, qint64 now) const;
    /// Проверяет ПИН-код и учитывает ошибки входа.
    bool login(int number, const QString& pin, qint64 now);
    /// Пополнение или снятие наличных.
    bool perform(int number, const Operation& operation, int amount);
    /// Переводит деньги между разными картами или оставляет оба счёта без изменений.
    bool transfer(int from, int to, int amount);
    /// Проверяет файл и восстанавливает счета по журналам операций.
    bool load(const QString& path);
    /// Заменяет файл только после успешной записи всех карт.
    bool save(const QString& path) const;
};
