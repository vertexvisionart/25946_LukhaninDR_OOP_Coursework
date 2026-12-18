#pragma once

#include <vector>

/// @brief Операция по счёту.
/// Определяет, как изменится баланс. Лимиты проверяет Client::apply().
class Operation {
public:
    /// @brief Вычисляет изменение баланса.
    /// @param amount Сумма операции в рублях без знака.
    /// @return Положительное число для пополнения и отрицательное для снятия.
    virtual int change(int amount) const = 0;
    /// Освобождает объект операции при удалении через указатель на базовый класс.
    virtual ~Operation() = default;
};

/// @brief Пополнение счёта.
class Deposit : public Operation {
public:
    int change(int amount) const override { return amount; }
};

/// @brief Снятие денег со счёта.
class Withdrawal : public Operation {
public:
    int change(int amount) const override { return -amount; }
};

/// Запись в истории счёта.
struct Entry {
    int amount;    ///< Изменение баланса со знаком.
    int otherCard; ///< Номер второй карты или 0 для операций с наличными.
};

/// Счёт с балансом в целых рублях и историей успешных операций.
class Client {
private:
    int balance = 0;
    std::vector<Entry> history;

public:
    /// Текущий баланс.
    int getBalance() const;
    /// Журнал от первой операции до последней.
    const std::vector<Entry>& getHistory() const;

    /// Применяет операцию на сумму от 1 до 100 000 рублей.
    /// При переводе otherCard содержит номер второй карты.
    /// При выходе за пределы баланса 0–1 000 000 счёт остаётся без изменений.
    bool apply(const Operation& operation, int amount, int otherCard = 0);
};
