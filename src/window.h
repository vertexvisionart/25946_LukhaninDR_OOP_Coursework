#pragma once

#include "client.h"
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QSpinBox>
#include <QStackedWidget>

/// @brief Главное окно банкомата.
/// После проверки ПИН-кода окно показывает баланс и историю выбранной карты.
/// При выходе пользователь возвращается к выбору карты. Данные обоих счетов
/// сохраняются до закрытия окна.
class Window : public QStackedWidget {
private:
    Client clients[2] = {Client("1234"), Client("4321")};
    int current = -1;
    Deposit deposit;
    Withdrawal withdrawal;

    QComboBox* card;
    QLineEdit* pin;
    QLabel* loginError;
    QLabel* balance;
    QSpinBox* amount;
    QLabel* message;
    QListWidget* history;

    void login();
    void logout();
    void perform(const Operation& operation);
    void showAccount();

public:
    /// Создаёт страницы входа и работы со счётом и показывает форму входа.
    Window();
};
