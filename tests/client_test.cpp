#include "client.h"
#include <gtest/gtest.h>

TEST(Client, History) {
    Client a;
    Deposit deposit;
    Withdrawal withdrawal;
    EXPECT_TRUE(a.apply(deposit, 500));
    EXPECT_TRUE(a.apply(withdrawal, 100));
    EXPECT_FALSE(a.apply(withdrawal, 500));
    EXPECT_EQ(a.getBalance(), 400);
    ASSERT_EQ(a.getHistory().size(), 2u);
    EXPECT_EQ(a.getHistory()[0].amount, 500);
    EXPECT_EQ(a.getHistory()[1].amount, -100);
    EXPECT_EQ(a.getHistory()[1].otherCard, 0);
}

TEST(Client, WithdrawAll) {
    Client a;
    EXPECT_TRUE(a.apply(Deposit(), 100));
    EXPECT_TRUE(a.apply(Withdrawal(), 100));
    EXPECT_EQ(a.getBalance(), 0);
}

TEST(Client, InvalidAmount) {
    Client a;
    EXPECT_FALSE(a.apply(Withdrawal(), -100));
    EXPECT_FALSE(a.apply(Deposit(), 0));
    EXPECT_FALSE(a.apply(Deposit(), 100001));
    EXPECT_TRUE(a.getHistory().empty());
}

TEST(Client, SeparateAccounts) {
    Client a;
    Client b;
    a.apply(Deposit(), 300);
    EXPECT_EQ(b.getBalance(), 0);
    EXPECT_TRUE(b.getHistory().empty());
}

TEST(Client, BalanceLimit) {
    Client a;
    for (int i = 0; i < 10; ++i)
        EXPECT_TRUE(a.apply(Deposit(), 100000));
    EXPECT_FALSE(a.apply(Deposit(), 1));
    EXPECT_EQ(a.getBalance(), 1000000);
}
