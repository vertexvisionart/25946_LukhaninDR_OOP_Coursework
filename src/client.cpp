#include "client.h"

int Client::getBalance() const {
    return balance;
}

const std::vector<Entry>& Client::getHistory() const {
    return history;
}

bool Client::apply(const Operation& operation, int amount, int otherCard) {
    if (amount <= 0 || amount > 100000)
        return false;

    int delta = operation.change(amount);
    int newBalance = balance + delta;
    if (newBalance < 0 || newBalance > 1000000)
        return false;

    history.push_back({delta, otherCard});
    balance = newBalance;
    return true;
}
