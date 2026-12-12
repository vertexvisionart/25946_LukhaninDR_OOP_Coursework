#include "window.h"
#include <QPushButton>
#include <QVBoxLayout>

Window::Window() {
    setWindowTitle("Банкомат");
    resize(320, 320);

    auto* start = new QWidget;
    auto* form = new QVBoxLayout(start);
    card = new QComboBox;
    card->addItem("4027 - Данил");
    card->addItem("4028 - Катя");
    pin = new QLineEdit;
    pin->setEchoMode(QLineEdit::Password);
    pin->setMaxLength(4);
    auto* enter = new QPushButton("Войти");
    loginError = new QLabel;

    form->addStretch();
    form->addWidget(new QLabel("Карта"));
    form->addWidget(card);
    form->addWidget(new QLabel("ПИН-код"));
    form->addWidget(pin);
    form->addWidget(enter);
    form->addWidget(loginError);
    form->addStretch();
    addWidget(start);

    auto* account = new QWidget;
    auto* layout = new QVBoxLayout(account);
    balance = new QLabel;
    balance->setObjectName("balance");
    amount = new QSpinBox;
    amount->setRange(0, 100000);
    amount->setSuffix(" ₽");
    amount->setSingleStep(100);
    auto* add = new QPushButton("Пополнить");
    auto* take = new QPushButton("Снять");
    auto* actions = new QHBoxLayout;
    actions->addWidget(add);
    actions->addWidget(take);
    message = new QLabel;
    history = new QListWidget;
    auto* exit = new QPushButton("Выйти");

    layout->addWidget(balance);
    layout->addWidget(new QLabel("Сумма от 1 до 100 000 ₽"));
    layout->addWidget(amount);
    layout->addLayout(actions);
    layout->addWidget(message);
    layout->addWidget(new QLabel("История операций"));
    layout->addWidget(history);
    layout->addWidget(exit);
    addWidget(account);

    connect(enter, &QPushButton::clicked, this, &Window::login);
    connect(pin, &QLineEdit::returnPressed, this, &Window::login);
    connect(add, &QPushButton::clicked, this, [this] { perform(deposit); });
    connect(take, &QPushButton::clicked, this, [this] { perform(withdrawal); });
    connect(exit, &QPushButton::clicked, this, &Window::logout);
    pin->setFocus();
}

void Window::login() {
    int index = card->currentIndex();
    bool correct = clients[index].checkPin(pin->text().toStdString());
    pin->clear();
    if (!correct) {
        loginError->setText("Неверный ПИН-код");
        pin->setFocus();
        return;
    }
    current = index;
    loginError->clear();
    showAccount();
    setCurrentIndex(1);
    amount->setFocus();
    amount->selectAll();
}

void Window::logout() {
    current = -1;
    balance->clear();
    history->clear();
    message->clear();
    amount->setValue(0);
    setCurrentIndex(0);
    pin->setFocus();
}

void Window::perform(const Operation& operation) {
    if (current == -1)
        return;

    int sum = amount->value();
    if (sum == 0) {
        message->setText("Введите положительную сумму");
    } else if (clients[current].apply(operation, sum)) {
        showAccount();
        message->setText("Операция выполнена");
        amount->setValue(0);
    } else if (operation.change(sum) < 0) {
        message->setText("Недостаточно средств");
    } else {
        message->setText("Лимит баланса 1 000 000 ₽");
    }
}

void Window::showAccount() {
    const Client& client = clients[current];
    balance->setText(card->currentText() + "\nБаланс  " + QString::number(client.getBalance()) + " ₽");
    history->clear();
    for (int delta : client.getHistory()) {
        if (delta > 0)
            history->addItem("Пополнение  +" + QString::number(delta) + " ₽");
        else
            history->addItem("Снятие  −" + QString::number(-delta) + " ₽");
    }
    history->scrollToBottom();
}
