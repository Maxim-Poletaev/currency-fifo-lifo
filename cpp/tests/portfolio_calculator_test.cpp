#include <stdexcept>
#include <gtest/gtest.h>
#include "portfolio_calculator.hpp"

// Тест 1. Покупка валюты
TEST(PortfolioCalculatorTest, BuyCurrency) {
    PortfolioCalculator calculator(AccountingMethod::FIFO);

    std::vector<Transaction> transactions = {
        {"2026-01-10", OperationType::BUY,
         "USD", 100.0, 80.0, 100.0}
    };

    calculator.processTransactions(transactions);

    auto report = calculator.buildReport({
        {"USD", 90.0}
    });

    ASSERT_EQ(report.balances.size(), 1u);

    EXPECT_EQ(report.balances[0].currency, "USD");
    EXPECT_NEAR(report.balances[0].totalAmount, 100.0, 1e-6);
    EXPECT_NEAR(report.balances[0].weightedAvgCostRub, 81.0, 1e-6);
    EXPECT_NEAR(report.balances[0].currentValueRub, 9000.0, 1e-6);
    EXPECT_NEAR(report.balances[0].unrealizedPnlRub, 900.0, 1e-6);
    EXPECT_NEAR(report.totalFeesRub, 100.0, 1e-6);
}

// Тест 2. Расчёт методом FIFO
TEST(PortfolioCalculatorTest, FifoCalculation) {
    PortfolioCalculator calculator(AccountingMethod::FIFO);

    std::vector<Transaction> transactions = {
        {"2026-01-10", OperationType::BUY,
         "USD", 1000.0, 90.50, 150.0},

        {"2026-02-15", OperationType::BUY,
         "USD", 500.0, 92.0, 80.0},

        {"2026-03-20", OperationType::SELL,
         "USD", 1200.0, 95.0, 200.0}
    };

    calculator.processTransactions(transactions);

    auto report = calculator.buildReport({
        {"USD", 96.0}
    });

    ASSERT_EQ(report.closedDeals.size(), 1u);
    ASSERT_EQ(report.balances.size(), 1u);

    EXPECT_NEAR(report.closedDeals[0].matchedCostRub,
                109082.0, 1e-6);
    EXPECT_NEAR(report.totalRealizedPnlRub, 4718.0, 1e-6);
    EXPECT_NEAR(report.balances[0].totalAmount, 300.0, 1e-6);
    EXPECT_NEAR(report.balances[0].unrealizedPnlRub,
                1152.0, 1e-6);
    EXPECT_NEAR(report.totalFeesRub, 430.0, 1e-6);
}

// Тест 3. Расчёт методом LIFO
TEST(PortfolioCalculatorTest, LifoCalculation) {
    PortfolioCalculator calculator(AccountingMethod::LIFO);

    std::vector<Transaction> transactions = {
        {"2026-01-10", OperationType::BUY,
         "USD", 1000.0, 90.50, 150.0},

        {"2026-02-15", OperationType::BUY,
         "USD", 500.0, 92.0, 80.0},

        {"2026-03-20", OperationType::SELL,
         "USD", 1200.0, 95.0, 200.0}
    };

    calculator.processTransactions(transactions);

    auto report = calculator.buildReport({
        {"USD", 96.0}
    });

    ASSERT_EQ(report.closedDeals.size(), 1u);
    ASSERT_EQ(report.balances.size(), 1u);

    EXPECT_NEAR(report.closedDeals[0].matchedCostRub,
                109535.0, 1e-6);
    EXPECT_NEAR(report.totalRealizedPnlRub, 4265.0, 1e-6);
    EXPECT_NEAR(report.balances[0].totalAmount, 300.0, 1e-6);
    EXPECT_NEAR(report.balances[0].unrealizedPnlRub,
                1605.0, 1e-6);
    EXPECT_NEAR(report.totalFeesRub, 430.0, 1e-6);
}

// Тест 4. Продажа всего остатка валюты
TEST(PortfolioCalculatorTest, SellEntireBalance) {
    PortfolioCalculator calculator(AccountingMethod::FIFO);

    std::vector<Transaction> transactions = {
        {"2026-01-10", OperationType::BUY,
         "USD", 100.0, 80.0, 0.0},

        {"2026-02-10", OperationType::SELL,
         "USD", 100.0, 90.0, 0.0}
    };

    calculator.processTransactions(transactions);

    auto report = calculator.buildReport({
        {"USD", 95.0}
    });

    EXPECT_TRUE(report.balances.empty());
    ASSERT_EQ(report.closedDeals.size(), 1u);

    EXPECT_NEAR(report.totalRealizedPnlRub,
                1000.0, 1e-6);
}

// Тест 5. Продажа из трёх партий по FIFO
TEST(PortfolioCalculatorTest, SellAcrossThreeLotsFifo) {
    PortfolioCalculator calculator(AccountingMethod::FIFO);

    std::vector<Transaction> transactions = {
        {"2026-01-10", OperationType::BUY,
         "USD", 100.0, 80.0, 0.0},

        {"2026-01-20", OperationType::BUY,
         "USD", 100.0, 85.0, 0.0},

        {"2026-02-10", OperationType::BUY,
         "USD", 100.0, 90.0, 0.0},

        {"2026-03-10", OperationType::SELL,
         "USD", 250.0, 100.0, 0.0}
    };

    calculator.processTransactions(transactions);

    auto report = calculator.buildReport({
        {"USD", 100.0}
    });

    ASSERT_EQ(report.closedDeals.size(), 1u);
    ASSERT_EQ(report.balances.size(), 1u);

    EXPECT_NEAR(report.closedDeals[0].matchedCostRub,
                21000.0, 1e-6);
    EXPECT_NEAR(report.totalRealizedPnlRub,
                4000.0, 1e-6);
    EXPECT_NEAR(report.balances[0].totalAmount,
                50.0, 1e-6);
    EXPECT_NEAR(report.balances[0].weightedAvgCostRub,
                90.0, 1e-6);
}

// Тест 6. Продажа из трёх партий по LIFO
TEST(PortfolioCalculatorTest, SellAcrossThreeLotsLifo) {
    PortfolioCalculator calculator(AccountingMethod::LIFO);

    std::vector<Transaction> transactions = {
        {"2026-01-10", OperationType::BUY,
         "USD", 100.0, 80.0, 0.0},

        {"2026-01-20", OperationType::BUY,
         "USD", 100.0, 85.0, 0.0},

        {"2026-02-10", OperationType::BUY,
         "USD", 100.0, 90.0, 0.0},

        {"2026-03-10", OperationType::SELL,
         "USD", 250.0, 100.0, 0.0}
    };

    calculator.processTransactions(transactions);

    auto report = calculator.buildReport({
        {"USD", 100.0}
    });

    ASSERT_EQ(report.closedDeals.size(), 1u);
    ASSERT_EQ(report.balances.size(), 1u);

    EXPECT_NEAR(report.closedDeals[0].matchedCostRub,
                21500.0, 1e-6);
    EXPECT_NEAR(report.totalRealizedPnlRub,
                3500.0, 1e-6);
    EXPECT_NEAR(report.balances[0].totalAmount,
                50.0, 1e-6);
    EXPECT_NEAR(report.balances[0].weightedAvgCostRub,
                80.0, 1e-6);
}

// Тест 7. Продажа сверх доступного остатка
TEST(PortfolioCalculatorTest, InsufficientFunds) {
    PortfolioCalculator calculator(AccountingMethod::FIFO);

    calculator.processTransactions({
        {"2026-01-10", OperationType::BUY,
         "USD", 100.0, 80.0, 0.0}
    });

    std::vector<Transaction> invalidTransactions = {
        {"2026-02-10", OperationType::SELL,
         "USD", 101.0, 90.0, 0.0}
    };

    EXPECT_THROW(
        calculator.processTransactions(invalidTransactions),
        std::runtime_error
    );

    auto report = calculator.buildReport({
        {"USD", 90.0}
    });

    ASSERT_EQ(report.balances.size(), 1u);

    EXPECT_NEAR(report.balances[0].totalAmount,
                100.0, 1e-6);

    EXPECT_TRUE(report.closedDeals.empty());

    EXPECT_NEAR(report.totalRealizedPnlRub,
                0.0, 1e-6);
}

// Тест 8. Продажа при отсутствии валюты
TEST(PortfolioCalculatorTest, SellWithoutBuying) {
    PortfolioCalculator calculator(AccountingMethod::FIFO);

    std::vector<Transaction> transactions = {
        {"2026-01-10", OperationType::SELL,
         "USD", 50.0, 90.0, 0.0}
    };

    EXPECT_THROW(
        calculator.processTransactions(transactions),
        std::runtime_error
    );

    auto report = calculator.buildReport({});

    EXPECT_TRUE(report.balances.empty());
    EXPECT_TRUE(report.closedDeals.empty());

    EXPECT_NEAR(report.totalRealizedPnlRub,
                0.0, 1e-6);
}

// Тест 9. Пустая история операций
TEST(PortfolioCalculatorTest, EmptyTransactions) {
    PortfolioCalculator calculator(AccountingMethod::FIFO);

    std::vector<Transaction> transactions;

    calculator.processTransactions(transactions);

    auto report = calculator.buildReport({});

    EXPECT_TRUE(report.balances.empty());
    EXPECT_TRUE(report.closedDeals.empty());

    EXPECT_NEAR(report.totalRealizedPnlRub,
                0.0, 1e-6);

    EXPECT_NEAR(report.totalFeesRub,
                0.0, 1e-6);

    EXPECT_NEAR(report.taxableBaseRub,
                0.0, 1e-6);
}

// Тест 10. Операции без комиссии
TEST(PortfolioCalculatorTest, ZeroCommission) {
    PortfolioCalculator calculator(AccountingMethod::FIFO);

    calculator.processTransactions({
        {"2026-01-10", OperationType::BUY,
         "USD", 200.0, 80.0, 0.0},

        {"2026-02-10", OperationType::SELL,
         "USD", 100.0, 90.0, 0.0}
    });

    auto report = calculator.buildReport({
        {"USD", 90.0}
    });

    ASSERT_EQ(report.balances.size(), 1u);

    EXPECT_NEAR(report.totalFeesRub, 0.0, 1e-6);

    EXPECT_NEAR(report.totalRealizedPnlRub,
                1000.0, 1e-6);

    EXPECT_NEAR(report.balances[0].totalAmount,
                100.0, 1e-6);

    EXPECT_NEAR(report.balances[0].weightedAvgCostRub,
                80.0, 1e-6);
}

// Тест 11. Дробные объёмы валюты
TEST(PortfolioCalculatorTest, FractionalAmount) {
    PortfolioCalculator calculator(AccountingMethod::FIFO);

    calculator.processTransactions({
        {"2026-01-10", OperationType::BUY,
         "USD", 0.03, 80.0, 0.0},

        {"2026-02-10", OperationType::SELL,
         "USD", 0.01, 100.0, 0.0}
    });

    auto report = calculator.buildReport({
        {"USD", 100.0}
    });

    ASSERT_EQ(report.balances.size(), 1u);

    EXPECT_NEAR(report.totalRealizedPnlRub,
                0.20, 1e-6);

    EXPECT_NEAR(report.balances[0].totalAmount,
                0.02, 1e-6);

    EXPECT_NEAR(report.balances[0].currentValueRub,
                2.0, 1e-6);

    EXPECT_NEAR(report.balances[0].unrealizedPnlRub,
                0.40, 1e-6);
}

// Тест 12. Независимый учёт разных валют
TEST(PortfolioCalculatorTest, MultipleCurrencies) {
    PortfolioCalculator calculator(AccountingMethod::FIFO);

    calculator.processTransactions({
        {"2026-01-10", OperationType::BUY,
         "USD", 100.0, 80.0, 0.0},

        {"2026-01-20", OperationType::BUY,
         "EUR", 200.0, 90.0, 0.0},

        {"2026-02-10", OperationType::SELL,
         "USD", 50.0, 100.0, 0.0}
    });

    auto report = calculator.buildReport({
        {"USD", 100.0},
        {"EUR", 95.0}
    });

    ASSERT_EQ(report.balances.size(), 2u);
    ASSERT_EQ(report.closedDeals.size(), 1u);

    // Поиск остатков каждой валюты
    for (const auto& balance : report.balances) {
        if (balance.currency == "USD") {
            EXPECT_NEAR(balance.totalAmount,
                        50.0, 1e-6);
            EXPECT_NEAR(balance.currentValueRub,
                        5000.0, 1e-6);
        } else if (balance.currency == "EUR") {
            EXPECT_NEAR(balance.totalAmount,
                        200.0, 1e-6);
            EXPECT_NEAR(balance.currentValueRub,
                        19000.0, 1e-6);
        } else {
            ADD_FAILURE() << "Unexpected currency";
        }
    }

    EXPECT_NE(report.balances[0].currency,
              report.balances[1].currency);

    EXPECT_NEAR(report.totalRealizedPnlRub,
                1000.0, 1e-6);
}

// Тест 13. Округление финансового результата
TEST(PortfolioCalculatorTest, RoundingHalfCent) {
    PortfolioCalculator calculator(AccountingMethod::FIFO);

    calculator.processTransactions({
        {"2026-01-10", OperationType::BUY,
         "USD", 1.0, 80.0, 0.0},

        {"2026-02-10", OperationType::SELL,
         "USD", 1.0, 80.125, 0.0}
    });

    auto report = calculator.buildReport({});

    EXPECT_NEAR(report.totalRealizedPnlRub,
                0.13, 1e-6);
}

// Тест 14. Сальдирование прибыли и убытков
TEST(PortfolioCalculatorTest, TaxBaseNetting) {
    PortfolioCalculator calculator(AccountingMethod::FIFO);

    calculator.processTransactions({
        {"2026-01-10", OperationType::BUY,
         "USD", 100.0, 80.0, 0.0},

        {"2026-01-20", OperationType::SELL,
         "USD", 100.0, 90.0, 0.0},

        {"2026-02-10", OperationType::BUY,
         "USD", 100.0, 80.0, 0.0},

        {"2026-02-20", OperationType::SELL,
         "USD", 100.0, 76.0, 0.0}
    });

    auto report = calculator.buildReport({});

    ASSERT_EQ(report.closedDeals.size(), 2u);

    EXPECT_NEAR(
        report.totalRealizedPnlRub,
        600.0, 1e-6
    );

    EXPECT_NEAR(
        report.taxableBaseRub,
        600.0, 1e-6
    );
}