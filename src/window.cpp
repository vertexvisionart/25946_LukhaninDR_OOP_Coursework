#include "window.h"
#include <QDateTime>
#include <QRegularExpressionValidator>
#include <QVBoxLayout>
#include <utility>

static QLineEdit* pinField() {
    auto* field = new QLineEdit;
    field->setEchoMode(QLineEdit::Password);
    field->setMaxLength(4);
    field->setPlaceholderText("4 цифры");
    field->setValidator(new QRegularExpressionValidator(QRegularExpression("[0-9]{0,4}"), field));
    return field;
}

Window::Window(const QString& path) : filePath(path) {
    setWindowTitle("Банкомат");
    resize(420, 555);
    setStyleSheet(R"(
        QWidget { background: #f5f7fa; color: #172e43; font-size: 15px; }
        QLabel#title { font-size: 28px; font-weight: bold; }
        QLabel#error { color: #aa3826; font-size: 14px; }
        QComboBox, QLineEdit, QSpinBox, QListWidget {
            background: white; border: 1px solid #c8d3dd; border-radius: 7px;
            padding: 8px; selection-background-color: #087968; selection-color: white;
        }
        QComboBox:focus, QLineEdit:focus, QSpinBox:focus { border-color: #087968; }
        QComboBox::drop-down { border: none; width: 30px; }
        QComboBox::down-arrow { image: url(:/qt-project.org/styles/commonstyle/images/arrow-down-16.png); }
        QPushButton { background: #087968; color: white; border-radius: 7px;
                      padding: 10px 16px; font-weight: bold; }
        QPushButton:hover { background: #066758; }
        QPushButton#take { background: #18374f; }
        QPushButton#take:hover { background: #254f6c; }
        QPushButton:disabled { background: #91a1ac; }
        QPushButton#exit { color: #087060; background: transparent; padding: 5px; }
        QPushButton#exit:hover { background: #e2eeed; }
        QWidget#summary { background: #142f48; border-radius: 12px; }
        #summary QLabel { background: transparent; color: #bdece1; }
        QLabel#balance { font-size: 30px; font-weight: bold; color: white; }
        QListWidget::item { padding: 4px; }
    )");

    auto* start = new QWidget;
    auto* form = new QVBoxLayout(start);
    form->setContentsMargins(28, 22, 28, 22);
    form->setSpacing(10);
    auto* title = new QLabel("Вход в банкомат");
    title->setObjectName("title");
    card = new QComboBox;
    card->setPlaceholderText("Пока нет карт");
    pin = pinField();
    auto* create = new QPushButton("Создать карту");
    create->setObjectName("take");
    enter = new QPushButton("Войти");
    loginError = new QLabel;
    loginError->setObjectName("error");
    loginError->setWordWrap(true);
    loginError->setMinimumHeight(40);
    loginError->setAlignment(Qt::AlignTop);

    form->addStretch();
    form->addWidget(title);
    form->addSpacing(14);
    form->addWidget(new QLabel("Карта"));
    form->addWidget(card);
    form->addWidget(new QLabel("ПИН-код"));
    form->addWidget(pin);
    form->addSpacing(6);
    form->addWidget(enter);
    form->addWidget(loginError);
    form->addWidget(create);
    form->addStretch();
    addWidget(start);

    auto* account = new QWidget;
    auto* layout = new QVBoxLayout(account);
    layout->setContentsMargins(20, 20, 20, 14);
    layout->setSpacing(9);
    auto* summary = new QWidget;
    summary->setObjectName("summary");
    auto* info = new QVBoxLayout(summary);
    info->setContentsMargins(18, 12, 18, 14);
    info->setSpacing(3);
    owner = new QLabel;
    balance = new QLabel;
    balance->setObjectName("balance");
    auto* header = new QHBoxLayout;
    header->addWidget(new QLabel("Баланс"));
    header->addStretch();
    header->addWidget(owner);
    info->addLayout(header);
    info->addWidget(balance);

    amount = new QSpinBox;
    amount->setRange(0, 100000);
    amount->setSuffix(" ₽");
    amount->setSingleStep(100);
    amount->setButtonSymbols(QAbstractSpinBox::NoButtons);
    auto* add = new QPushButton("Пополнить");
    auto* take = new QPushButton("Снять");
    take->setObjectName("take");
    auto* actions = new QHBoxLayout;
    actions->addWidget(add);
    actions->addWidget(take);
    message = new QLabel;
    message->setMinimumHeight(21);
    history = new QListWidget;
    history->setWordWrap(true);
    history->setSelectionMode(QAbstractItemView::NoSelection);
    history->setMinimumHeight(82);
    auto* exit = new QPushButton("Выйти");
    exit->setObjectName("exit");

    layout->addWidget(summary);
    layout->addWidget(new QLabel("Сумма от 1 до 100 000 ₽"));
    layout->addWidget(amount);
    layout->addLayout(actions);
    auto* row = new QHBoxLayout;
    recipient = new QComboBox;
    recipient->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    send = new QPushButton("Перевести");
    row->addWidget(recipient, 1);
    row->addWidget(send);
    layout->addLayout(row);
    layout->addWidget(message);
    historyTitle = new QLabel;
    layout->addWidget(historyTitle);
    layout->addWidget(history, 1);
    layout->addWidget(exit);
    addWidget(account);

    auto* registration = new QWidget;
    auto* fields = new QVBoxLayout(registration);
    fields->setContentsMargins(28, 22, 28, 22);
    fields->setSpacing(10);
    auto* heading = new QLabel("Новая карта");
    heading->setObjectName("title");
    newName = new QLineEdit;
    newName->setPlaceholderText("Имя владельца");
    newName->setMaxLength(24);
    newPin = pinField();
    createError = new QLabel;
    createError->setObjectName("error");
    createError->setMinimumHeight(40);
    createError->setWordWrap(true);
    auto* confirm = new QPushButton("Создать карту");
    auto* back = new QPushButton("Отмена");
    back->setObjectName("exit");
    fields->addStretch();
    fields->addWidget(heading);
    fields->addSpacing(14);
    fields->addWidget(new QLabel("Владелец"));
    fields->addWidget(newName);
    fields->addWidget(new QLabel("Придумайте ПИН-код"));
    fields->addWidget(newPin);
    fields->addSpacing(6);
    fields->addWidget(confirm);
    fields->addWidget(back);
    fields->addWidget(createError);
    fields->addStretch();
    addWidget(registration);

    if (!session.load(filePath)) {
        create->setDisabled(true);
        loginError->setText("Ошибка чтения session.json. Проверьте файл и перезапустите банкомат.");
        pin->setDisabled(true);
        enter->setDisabled(true);
        card->setDisabled(true);
        return;
    }
    connect(create, &QPushButton::clicked, this, [this] {
        timer.stop();
        pin->clear();
        newName->clear();
        createError->clear();
        setCurrentIndex(2);
        newName->setFocus();
    });
    connect(back, &QPushButton::clicked, this, [this] {
        newPin->clear();
        setCurrentIndex(0);
        updateLogin();
    });
    connect(confirm, &QPushButton::clicked, this, &Window::createCard);
    connect(newPin, &QLineEdit::returnPressed, this, &Window::createCard);
    connect(recipient, &QComboBox::currentIndexChanged, message, &QLabel::clear);
    connect(amount, &QSpinBox::valueChanged, message, &QLabel::clear);
    connect(send, &QPushButton::clicked, this, &Window::transfer);
    connect(enter, &QPushButton::clicked, this, &Window::login);
    connect(pin, &QLineEdit::returnPressed, this, &Window::login);
    connect(card, &QComboBox::currentIndexChanged, this, &Window::updateLogin);
    connect(&timer, &QTimer::timeout, this, &Window::updateLogin);
    connect(add, &QPushButton::clicked, this, [this] { perform(deposit); });
    connect(take, &QPushButton::clicked, this, [this] { perform(withdrawal); });
    connect(exit, &QPushButton::clicked, this, &Window::logout);
    refreshCards(0);
}

void Window::refreshCards(int selected) {
    card->clear();
    for (int number : session.numbers())
        card->addItem(session.card(number).name + "   •   " + QString::number(number), number);
    card->setCurrentIndex(selected ? card->findData(selected) : 0);
    card->setEnabled(card->count() > 0);
    updateLogin();
}

void Window::createCard() {
    Session next = session;
    if (card->count() && card->itemData(card->count() - 1).toInt() >= 9999) {
        createError->setText("Свободных номеров карт больше нет");
        return;
    }
    int number = next.createCard(newName->text(), newPin->text());
    if (!number) {
        createError->setText("Проверьте имя и ПИН-код из четырёх цифр");
        return;
    }
    if (!next.save(filePath)) {
        createError->setText("Не удалось сохранить карту");
        return;
    }
    session = std::move(next);
    newPin->clear();
    setCurrentIndex(0);
    refreshCards(number);
}

void Window::updateLogin() {
    int number = card->currentData().toInt();
    if (!number) {
        timer.stop();
        loginError->clear();
        pin->setEnabled(false);
        enter->setEnabled(false);
        return;
    }
    int seconds = session.secondsLeft(number, QDateTime::currentSecsSinceEpoch());
    pin->clear();
    pin->setEnabled(seconds == 0);
    enter->setEnabled(seconds == 0);
    if (seconds > 0) {
        loginError->setText(QString("Три ошибки. Вход через %1 с").arg(seconds));
        timer.start(1000);
        return;
    }
    timer.stop();
    loginError->clear();
    int left = Session::maxAttempts - session.card(number).failures;
    if (left < Session::maxAttempts)
        loginError->setText(QString("Осталось попыток: %1").arg(left));
    pin->setFocus();
}

void Window::login() {
    int number = card->currentData().toInt();
    if (pin->text().size() != 4) {
        loginError->setText("Введите 4 цифры ПИН-кода");
        pin->setFocus();
        return;
    }

    Session next = session;
    bool correct = next.login(number, pin->text(), QDateTime::currentSecsSinceEpoch());
    pin->clear();
    if (!next.save(filePath)) {
        loginError->setText("Не удалось сохранить данные карты");
        return;
    }
    session = std::move(next);
    if (!correct) {
        updateLogin();
        if (pin->isEnabled())
            loginError->setText("Неверный ПИН-код. " + loginError->text());
        return;
    }
    current = number;
    recipient->clear();
    for (int other : session.numbers()) {
        if (other != current)
            recipient->addItem(QString::number(other) + "  •  " + session.card(other).name, other);
    }
    bool available = recipient->count() > 0;
    recipient->setPlaceholderText(available ? "Получатель" : "Нет других карт");
    recipient->setCurrentIndex(-1);
    recipient->setEnabled(available);
    send->setEnabled(available);
    loginError->clear();
    showAccount();
    setCurrentIndex(1);
    amount->setFocus();
    amount->selectAll();
}

void Window::logout() {
    current = 0;
    owner->clear();
    balance->clear();
    history->clear();
    historyTitle->clear();
    message->clear();
    amount->setValue(0);
    setCurrentIndex(0);
    updateLogin();
}

void Window::perform(const Operation& operation) {
    if (!current)
        return;

    int sum = amount->value();
    Session next = session;
    message->setStyleSheet("color: #aa3826; font-size: 14px;");
    if (sum == 0) {
        message->setText("Введите положительную сумму");
    } else if (!next.perform(current, operation, sum)) {
        message->setText(operation.change(sum) < 0 ? "Недостаточно средств"
                                                  : "Лимит баланса 1 000 000 ₽");
    } else {
        finishOperation(next);
    }
    amount->setFocus();
    amount->selectAll();
}

void Window::transfer() {
    int to = recipient->currentData().toInt();
    int sum = amount->value();
    Session next = session;
    message->setStyleSheet("color: #aa3826; font-size: 14px;");
    if (!to)
        message->setText("Выберите получателя");
    else if (!sum)
        message->setText("Введите положительную сумму");
    else if (!next.transfer(current, to, sum))
        message->setText(sum > session.card(current).account.getBalance()
                         ? "Недостаточно средств" : "Превышен лимит получателя");
    else
        finishOperation(next);
    amount->setFocus();
    amount->selectAll();
}

void Window::finishOperation(Session& next) {
    if (!next.save(filePath)) {
        message->setText("Ошибка записи. Операция отменена");
    } else {
        session = std::move(next);
        showAccount();
        message->setStyleSheet("color: #006955; font-size: 14px;");
        amount->setValue(0);
        recipient->setCurrentIndex(-1);
        message->setText("Операция выполнена");
    }
}

void Window::showAccount() {
    const Client& client = session.card(current).account;
    owner->setText(card->currentText());
    balance->setText(QString::number(client.getBalance()) + " ₽");
    history->clear();
    historyTitle->setText(client.getHistory().empty() ? "Операций пока нет" : "История операций");
    for (const Entry& entry : client.getHistory()) {
        QString label = entry.amount > 0 ? "Пополнение" : "Снятие";
        if (entry.otherCard) {
            label = entry.amount > 0 ? "Перевод от " : "Перевод для ";
            label += "«" + session.card(entry.otherCard).name + "» (" + QString::number(entry.otherCard) + ")";
        }
        QString sign = entry.amount > 0 ? "  +" : "  −";
        auto* item = new QListWidgetItem(label + sign + QString::number(std::abs(entry.amount)) + " ₽", history);
        item->setToolTip(item->text());
    }
    history->scrollToBottom();
}
