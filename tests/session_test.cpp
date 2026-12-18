#include "session.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <gtest/gtest.h>

TEST(Session, CreateCards) {
    Session s;
    EXPECT_TRUE(s.numbers().isEmpty());
    int a = s.createCard(" Данил ", "0123");
    int b = s.createCard("Данил", "4321");
    EXPECT_NE(a, b);
    ASSERT_EQ(s.numbers().size(), 2);
    EXPECT_EQ(s.card(a).name, "Данил");
    EXPECT_EQ(s.card(b).account.getBalance(), 0);
    EXPECT_FALSE(s.login(a, "123", 1));
    EXPECT_TRUE(s.login(a, "0123", 2));
    EXPECT_EQ(s.card(a).failures, 0);
    EXPECT_FALSE(s.login(b, "0123", 2));
    EXPECT_TRUE(s.login(b, "4321", 3));
}

TEST(Session, InvalidCard) {
    Session s;
    EXPECT_EQ(s.createCard("  ", "1111"), 0);
    EXPECT_EQ(s.createCard("Иван", "12a4"), 0);
    EXPECT_EQ(s.createCard("Иван", "123"), 0);
    EXPECT_FALSE(s.login(1001, "1234", 1));
    EXPECT_FALSE(s.perform(1001, Deposit(), 1));
    EXPECT_TRUE(s.numbers().isEmpty());
}

TEST(Session, Restart) {
    QTemporaryDir dir;
    QString path = dir.filePath("session.json");
    Session first;
    ASSERT_TRUE(first.load(path));
    int a = first.createCard("Данил", "1234");
    int b = first.createCard("Катя", "4321");
    int c = first.createCard("Иван", "0000");
    ASSERT_TRUE(first.perform(a, Deposit(), 500));
    ASSERT_TRUE(first.perform(a, Withdrawal(), 100));
    ASSERT_TRUE(first.transfer(a, b, 150));
    ASSERT_TRUE(first.transfer(b, c, 60));
    ASSERT_TRUE(first.save(path));

    Session second;
    ASSERT_TRUE(second.load(path));
    ASSERT_EQ(second.numbers().size(), 3);
    EXPECT_TRUE(second.login(c, "0000", 10));
    EXPECT_EQ(second.card(a).account.getBalance(), 250);
    EXPECT_EQ(second.card(b).account.getBalance(), 90);
    EXPECT_EQ(second.card(c).account.getBalance(), 60);
    EXPECT_EQ(second.card(b).name, "Катя");
    const auto& entries = second.card(b).account.getHistory();
    ASSERT_EQ(entries.size(), 2u);
    EXPECT_EQ(entries[0].amount, 150);
    EXPECT_EQ(entries[0].otherCard, a);
    EXPECT_EQ(entries[1].amount, -60);
    EXPECT_EQ(entries[1].otherCard, c);
    EXPECT_GT(second.createCard("Анна", "0030"), c);
}

TEST(Session, TransferAll) {
    Session s;
    int a = s.createCard("Антон", "1000");
    int b = s.createCard("Анна", "1000");
    ASSERT_TRUE(s.perform(a, Deposit(), 100000));
    ASSERT_TRUE(s.transfer(a, b, 100000));
    EXPECT_EQ(s.card(a).account.getBalance(), 0);
    EXPECT_EQ(s.card(b).account.getBalance(), 100000);
    EXPECT_EQ(s.card(a).account.getHistory().back().otherCard, b);
    EXPECT_EQ(s.card(b).account.getHistory().back().otherCard, a);
}

TEST(Session, TransferRejected) {
    Session s;
    int a = s.createCard("Данил", "1234");
    int b = s.createCard("Катя", "4321");
    ASSERT_TRUE(s.perform(a, Deposit(), 100));
    EXPECT_FALSE(s.transfer(a, a, 1));
    EXPECT_FALSE(s.transfer(a, 9999, 1));
    EXPECT_FALSE(s.transfer(a, b, 0));
    EXPECT_FALSE(s.transfer(a, b, -5));
    EXPECT_FALSE(s.transfer(a, b, 101));
    EXPECT_EQ(s.card(a).account.getBalance(), 100);
    EXPECT_EQ(s.card(a).account.getHistory().size(), 1u);
    EXPECT_TRUE(s.card(b).account.getHistory().empty());
}

TEST(Session, RecipientLimit) {
    Session s;
    int a = s.createCard("Данил", "1234");
    int b = s.createCard("Катя", "4321");
    ASSERT_TRUE(s.perform(a, Deposit(), 100));
    for (int i = 0; i < 10; ++i)
        ASSERT_TRUE(s.perform(b, Deposit(), 100000));
    EXPECT_FALSE(s.transfer(a, b, 1));
    EXPECT_EQ(s.card(a).account.getBalance(), 100);
    EXPECT_EQ(s.card(a).account.getHistory().size(), 1u);
    EXPECT_EQ(s.card(b).account.getHistory().size(), 10u);
}

TEST(Session, LockSurvivesRestart) {
    QTemporaryDir dir;
    QString path = dir.filePath("session.json");
    Session first;
    int a = first.createCard("Данил", "1234");
    int b = first.createCard("Катя", "4321");
    EXPECT_FALSE(first.login(a, "0000", 10));
    EXPECT_FALSE(first.login(a, "0000", 11));
    ASSERT_TRUE(first.save(path));

    Session second;
    ASSERT_TRUE(second.load(path));
    EXPECT_EQ(second.card(a).failures, 2);
    EXPECT_FALSE(second.login(a, "0000", 12));
    ASSERT_TRUE(second.save(path));

    Session third;
    ASSERT_TRUE(third.load(path));
    EXPECT_EQ(third.secondsLeft(a, 12), 30);
    EXPECT_TRUE(third.login(b, "4321", 13));
    EXPECT_FALSE(third.login(a, "1234", 41));
    EXPECT_TRUE(third.login(a, "1234", 42));
    EXPECT_EQ(third.card(a).failures, 0);
}

TEST(Session, ReadOldFile) {
    QTemporaryDir dir;
    QFile file(dir.filePath("session.json"));
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    file.write(R"({
        "4027":{"history":[500,-100],"failures":1,"blockedUntil":0},
        "4028":{"history":[200],"failures":0,"blockedUntil":0}
    })");
    file.close();
    Session s;
    ASSERT_TRUE(s.load(file.fileName()));
    EXPECT_EQ(s.card(4027).failures, 1);
    EXPECT_EQ(s.card(4027).account.getBalance(), 400);
    EXPECT_TRUE(s.login(4028, "4321", 1));
    EXPECT_TRUE(s.transfer(4028, 4027, 100));
    ASSERT_TRUE(s.save(file.fileName()));
    ASSERT_TRUE(s.load(file.fileName()));
    EXPECT_EQ(s.card(4027).account.getBalance(), 500);
}

TEST(Session, MissingTransfer) {
    QTemporaryDir dir;
    QFile file(dir.filePath("session.json"));
    Session s;
    int a = s.createCard("Данил", "1234");
    int b = s.createCard("Катя", "4321");
    ASSERT_TRUE(s.perform(a, Deposit(), 300));
    ASSERT_TRUE(s.transfer(a, b, 200));
    ASSERT_TRUE(s.save(file.fileName()));
    ASSERT_TRUE(file.open(QIODevice::ReadOnly));
    auto data = QJsonDocument::fromJson(file.readAll()).object();
    file.close();
    auto recipient = data[QString::number(b)].toObject();
    recipient["history"] = QJsonArray();
    data[QString::number(b)] = recipient;
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    file.write(QJsonDocument(data).toJson());
    file.close();
    EXPECT_FALSE(s.load(file.fileName()));
    EXPECT_EQ(s.card(b).account.getBalance(), 200);
}

TEST(Session, FileErrors) {
    QTemporaryDir dir;
    QFile file(dir.filePath("session.json"));
    Session s;
    ASSERT_TRUE(s.createCard("Данил", "1234"));
    for (auto bytes : {"invalid", R"({"1001":{}})", R"({"abc":{}})"}) {
        ASSERT_TRUE(file.open(QIODevice::WriteOnly));
        file.write(bytes);
        file.close();
        EXPECT_FALSE(s.load(file.fileName()));
    }
    EXPECT_EQ(s.numbers().size(), 1);
    EXPECT_FALSE(s.save(dir.path()));
}
