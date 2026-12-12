#pragma once

#include <string>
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

/// @brief Счёт клиента с ПИН-кодом и историей операций.
/// При создании счёта баланс равен нулю, история пуста.
class Client {
private:
    std::string pin;
    int balance = 0;
    std::vector<int> history;

public:
    /// @brief Создаёт счёт.
    /// @param code ПИН-код карты. Строка сохраняет ведущие нули.
    Client(const std::string& code);
    /// @brief Проверяет ПИН-код.
    /// @param code Код, введённый пользователем.
    /// @return true, если код совпадает с ПИН-кодом карты.
    bool checkPin(const std::string& code) const;
    /// @return Текущий баланс в рублях.
    int getBalance() const;
    /// @return История успешных операций от первой к последней.
    /// Пополнения записаны со знаком плюс, снятия со знаком минус.
    const std::vector<int>& getHistory() const;

    /// @brief Проводит операцию и записывает изменение баланса в историю.
    /// @param operation Пополнение или снятие.
    /// @param amount Сумма от 1 до 100 000 рублей включительно.
    /// @retval true Операция выполнена.
    /// @retval false Сумма вне допустимого диапазона или баланс после операции
    /// вышел бы за пределы от 0 до 1 000 000 рублей.
    /// @post При отказе баланс и история остаются прежними.
    bool apply(const Operation& operation, int amount);
};
