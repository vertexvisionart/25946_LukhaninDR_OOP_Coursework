#pragma once

#include "session.h"
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QStackedWidget>
#include <QTimer>

/// Окно входа и работы со счётом. При запуске требуется повторный вход.
class Window : public QStackedWidget {
private:
    Session session;
    QString filePath;
    int current = 0;
    Deposit deposit;
    Withdrawal withdrawal;

    QComboBox* card;
    QLineEdit* pin;
    QPushButton* enter;
    QLabel* loginError;
    QTimer timer;
    QLineEdit* newName;
    QLineEdit* newPin;
    QLabel* createError;
    QComboBox* recipient;
    QPushButton* send;
    QLabel* owner;
    QLabel* balance;
    QSpinBox* amount;
    QLabel* message;
    QLabel* historyTitle;
    QListWidget* history;

    void createCard();
    void refreshCards(int selected);
    void login();
    void transfer();
    void finishOperation(Session& next);
    void updateLogin();
    void logout();
    void perform(const Operation& operation);
    void showAccount();

public:
    /// Загружает данные из файла и открывает страницу входа.
    explicit Window(const QString& path);
};
