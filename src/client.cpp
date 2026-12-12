#include "client.h"

Client::Client(const std::string& code) : pin(code) {}

bool Client::checkPin(const std::string& code) const {
    return pin == code;
}

int Client::getBalance() const {
    return balance;
}

const std::vector<int>& Client::getHistory() const {
    return history;
}

bool Client::apply(const Operation& operation, int amount) {
    if (amount <= 0 || amount > 100000)
        return false;

    int delta = operation.change(amount);
    int newBalance = balance + delta;
    if (newBalance < 0 || newBalance > 1000000)
        return false;

    history.push_back(delta);
    balance = newBalance;
    return true;
}
