#include "client.h"
#include <gtest/gtest.h>

TEST(Client, Pin) {
    Client a("0123");
    EXPECT_TRUE(a.checkPin("0123"));
    EXPECT_FALSE(a.checkPin("123"));
    EXPECT_FALSE(a.checkPin("9999"));
}

TEST(Client, History) {
    Client a("1234");
    Deposit deposit;
    Withdrawal withdrawal;
    EXPECT_TRUE(a.apply(deposit, 500));
    EXPECT_TRUE(a.apply(withdrawal, 100));
    EXPECT_FALSE(a.apply(withdrawal, 500));
    EXPECT_EQ(a.getBalance(), 400);
    EXPECT_EQ(a.getHistory(), (std::vector<int>{500, -100}));
}

TEST(Client, WithdrawAll) {
    Client a("1234");
    EXPECT_TRUE(a.apply(Deposit(), 100));
    EXPECT_TRUE(a.apply(Withdrawal(), 100));
    EXPECT_EQ(a.getBalance(), 0);
}

TEST(Client, InvalidAmount) {
    Client a("1234");
    EXPECT_FALSE(a.apply(Withdrawal(), -100));
    EXPECT_FALSE(a.apply(Deposit(), 0));
    EXPECT_FALSE(a.apply(Deposit(), 100001));
    EXPECT_TRUE(a.getHistory().empty());
}

TEST(Client, SeparateAccounts) {
    Client a("1234");
    Client b("4321");
    a.apply(Deposit(), 300);
    EXPECT_EQ(b.getBalance(), 0);
    EXPECT_TRUE(b.getHistory().empty());
}

TEST(Client, BalanceLimit) {
    Client a("1234");
    for (int i = 0; i < 10; ++i)
        EXPECT_TRUE(a.apply(Deposit(), 100000));
    EXPECT_FALSE(a.apply(Deposit(), 1));
    EXPECT_EQ(a.getBalance(), 1000000);
}
