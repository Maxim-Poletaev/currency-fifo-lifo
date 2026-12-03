#include <iterator>
#include <gtest/gtest.h>
#include "file_manager.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <cstdlib>

namespace fs = std::filesystem;

class FileManagerTest : public ::testing::Test {
protected:
    FileManager manager;
    fs::path testDirectory;
    fs::path filePath;

    // Выполняется перед каждым тестом
    void SetUp() override {
        std::string pattern =
            (fs::temp_directory_path() /
             "currency_tests_XXXXXX").string();

        char* directory = mkdtemp(pattern.data());
        ASSERT_NE(directory, nullptr);

        testDirectory = directory;
        filePath = testDirectory / "transactions.csv";
    }

    // Выполняется после каждого теста
    void TearDown() override {
        if (!testDirectory.empty()) {
            fs::remove_all(testDirectory);
        }
    }

    // Создание временного CSV-файла
    void createCsv(const std::string& content) {
        std::ofstream file(filePath);

        if (!file) {
            throw std::runtime_error(
                "Cannot create test file"
            );
        }

        file << content;
    }
};

    // Группа №1. Чтение корректных данных
// Тест 1. Чтение корректного CSV
TEST_F(FileManagerTest, ReadValidCsv) {
    createCsv(
        "date,type,currency,amount,rate,fee\n"
        "2026-01-10,BUY,USD,100,80,10\n"
        "2026-02-10,SELL,USD,50,90,5\n"
    );

    auto transactions =
        manager.readTransactions(filePath.string());

    ASSERT_EQ(transactions.size(), 2u);

    EXPECT_EQ(transactions[0].currency, "USD");
    EXPECT_EQ(transactions[0].type, OperationType::BUY);
    EXPECT_EQ(transactions[1].type, OperationType::SELL);

    EXPECT_NEAR(transactions[0].amount, 100.0, 1e-6);
    EXPECT_NEAR(transactions[0].rate, 80.0, 1e-6);
    EXPECT_NEAR(transactions[0].fee, 10.0, 1e-6);
}

// Тест 2. Разделитель — точка с запятой
TEST_F(FileManagerTest, SemicolonDelimiter) {
    createCsv(
        "date;type;currency;amount;rate;fee\n"
        "2026-01-10;BUY;USD;100;80;0\n"
    );

    auto transactions =
        manager.readTransactions(filePath.string());

    ASSERT_EQ(transactions.size(), 1u);

    EXPECT_EQ(transactions[0].currency, "USD");
    EXPECT_NEAR(transactions[0].amount, 100.0, 1e-6);
}

// Тест 3. CSV содержит только заголовок
TEST_F(FileManagerTest, EmptyCsv) {
    createCsv(
        "date,type,currency,amount,rate,fee\n"
    );

    auto transactions =
        manager.readTransactions(filePath.string());

    EXPECT_TRUE(transactions.empty());
}

// Тест 4. Файл не существует
TEST_F(FileManagerTest, FileNotFound) {
    EXPECT_THROW(
        manager.readTransactions(filePath.string()),
        std::runtime_error
    );
}

    // Группа №2. Проверка стандартных ошибок ввода
// Тест 5. Отрицательное количество валюты
TEST_F(FileManagerTest, NegativeAmount) {
    createCsv(
        "date,type,currency,amount,rate,fee\n"
        "2026-01-10,BUY,USD,-100,80,0\n"
    );

    EXPECT_THROW(
        manager.readTransactions(filePath.string()),
        std::runtime_error
    );
}

// Тест 6. Нулевое количество валюты
TEST_F(FileManagerTest, ZeroAmount) {
    createCsv(
        "date,type,currency,amount,rate,fee\n"
        "2026-01-10,BUY,USD,0,80,0\n"
    );

    EXPECT_THROW(
        manager.readTransactions(filePath.string()),
        std::runtime_error
    );
}

// Тест 7. Отрицательный курс
TEST_F(FileManagerTest, NegativeRate) {
    createCsv(
        "date,type,currency,amount,rate,fee\n"
        "2026-01-10,BUY,USD,100,-80,0\n"
    );

    EXPECT_THROW(
        manager.readTransactions(filePath.string()),
        std::runtime_error
    );
}

// Тест 8. Отрицательная комиссия
TEST_F(FileManagerTest, NegativeFee) {
    createCsv(
        "date,type,currency,amount,rate,fee\n"
        "2026-01-10,BUY,USD,100,80,-10\n"
    );

    EXPECT_THROW(
        manager.readTransactions(filePath.string()),
        std::runtime_error
    );
}

// Тест 9. Неизвестный тип операции
TEST_F(FileManagerTest, UnknownOperationType) {
    createCsv(
        "date,type,currency,amount,rate,fee\n"
        "2026-01-10,TRANSFER,USD,100,80,0\n"
    );

    EXPECT_THROW(
        manager.readTransactions(filePath.string()),
        std::runtime_error
    );
}

// Тест 10. Нарушение хронологии
TEST_F(FileManagerTest, IncorrectChronology) {
    createCsv(
        "date,type,currency,amount,rate,fee\n"
        "2026-02-10,BUY,USD,100,80,0\n"
        "2026-01-10,BUY,USD,100,90,0\n"
    );

    EXPECT_THROW(
        manager.readTransactions(filePath.string()),
        std::runtime_error
    );
}

// Тест 11. Неправильное количество столбцов
TEST_F(FileManagerTest, InvalidColumnCount) {
    createCsv(
        "date,type,currency,amount,rate,fee\n"
        "2026-01-10,BUY,USD,100\n"
    );

    EXPECT_THROW(
        manager.readTransactions(filePath.string()),
        std::runtime_error
    );
}

    // Тесты, выявляющие дефекты программы
// Тест 12. Несуществующая календарная дата
TEST_F(FileManagerTest, InvalidCalendarDate) {
    createCsv(
        "date,type,currency,amount,rate,fee\n"
        "2026-99-99,BUY,USD,100,80,0\n"
    );

    EXPECT_THROW(
        manager.readTransactions(filePath.string()),
        std::exception
    );
}

// Тест 13. Посторонние символы в числе
TEST_F(FileManagerTest, InvalidNumericSuffix) {
    createCsv(
        "date,type,currency,amount,rate,fee\n"
        "2026-01-10,BUY,USD,100abc,80,0\n"
    );

    EXPECT_THROW(
        manager.readTransactions(filePath.string()),
        std::exception
    );
}

// Тест 14. Неопределённое числовое значение
TEST_F(FileManagerTest, NaNAmount) {
    createCsv(
        "date,type,currency,amount,rate,fee\n"
        "2026-01-10,BUY,USD,nan,80,0\n"
    );

    EXPECT_THROW(
        manager.readTransactions(filePath.string()),
        std::exception
    );
}

// Тест 15. Информативность сообщения об ошибке
TEST_F(FileManagerTest, ErrorContainsLineNumber) {
    createCsv(
        "date,type,currency,amount,rate,fee\n"
        "2026-01-10,BUY,USD,abc,80,0\n"
    );

    try {
        manager.readTransactions(filePath.string());

        FAIL() << "Expected an exception";
    }
    catch (const std::exception& e) {
        std::string message = e.what();

        EXPECT_TRUE(
        message.find("строка 2:") != std::string::npos ||
        message.find("Строка 2:") != std::string::npos ||
        message.find("строке 2:") != std::string::npos
        ) << "Actual error: " << message;
    }
}

    // Группа №1. Стандартные сценарии
// Тест 16. Чтение корректных курсов валют
TEST_F(FileManagerTest, ReadValidRates) {
    createCsv(
        "currency,rate\n"
        "USD,96.00\n"
        "EUR,105.00\n"
        "CNY,13.50\n"
    );

    auto rates =
        manager.readCurrentRates(filePath.string());

    ASSERT_EQ(rates.size(), 3u);

    EXPECT_NEAR(rates.at("USD"), 96.0, 1e-6);
    EXPECT_NEAR(rates.at("EUR"), 105.0, 1e-6);
    EXPECT_NEAR(rates.at("CNY"), 13.5, 1e-6);
}

// Тест 17. Разделитель — точка с запятой
TEST_F(FileManagerTest, RatesSemicolonDelimiter) {
    createCsv(
        "currency;rate\n"
        "USD;96.00\n"
        "EUR;105.00\n"
    );

    auto rates =
        manager.readCurrentRates(filePath.string());

    ASSERT_EQ(rates.size(), 2u);

    EXPECT_NEAR(rates.at("USD"), 96.0, 1e-6);
    EXPECT_NEAR(rates.at("EUR"), 105.0, 1e-6);
}

// Тест 18. Пустой справочник курсов
TEST_F(FileManagerTest, EmptyRatesFile) {
    createCsv("currency,rate\n");

    auto rates =
        manager.readCurrentRates(filePath.string());

    EXPECT_TRUE(rates.empty());
}

// Тест 19. Файл курсов не существует
TEST_F(FileManagerTest, RatesFileNotFound) {
    EXPECT_THROW(
        manager.readCurrentRates(filePath.string()),
        std::runtime_error
    );
}

// Тест 20. Отрицательный валютный курс
TEST_F(FileManagerTest, NegativeCurrencyRate) {
    createCsv(
        "currency,rate\n"
        "USD,-96.00\n"
    );

    EXPECT_THROW(
        manager.readCurrentRates(filePath.string()),
        std::runtime_error
    );
}

// Тест 21. Нулевой валютный курс
TEST_F(FileManagerTest, ZeroCurrencyRate) {
    createCsv(
        "currency,rate\n"
        "USD,0\n"
    );

    EXPECT_THROW(
        manager.readCurrentRates(filePath.string()),
        std::runtime_error
    );
}

    // Группа №2. Проверка некорректных данных
// Тест 22. Посторонние символы в курсе
TEST_F(FileManagerTest, InvalidRateSuffix) {
    createCsv(
        "currency,rate\n"
        "USD,96abc\n"
    );

    EXPECT_THROW(
        manager.readCurrentRates(filePath.string()),
        std::exception
    );
}

// Тест 23. Неопределённое значение курса
TEST_F(FileManagerTest, NaNCurrencyRate) {
    createCsv(
        "currency,rate\n"
        "USD,nan\n"
    );

    EXPECT_THROW(
        manager.readCurrentRates(filePath.string()),
        std::exception
    );
}

// Тест 24. Бесконечное значение курса
TEST_F(FileManagerTest, InfiniteCurrencyRate) {
    createCsv(
        "currency,rate\n"
        "USD,inf\n"
    );

    EXPECT_THROW(
        manager.readCurrentRates(filePath.string()),
        std::exception
    );
}

// Тест 25. Отсутствует код валюты
TEST_F(FileManagerTest, EmptyCurrencyCode) {
    createCsv(
        "currency,rate\n"
        ",96.00\n"
    );

    EXPECT_THROW(
        manager.readCurrentRates(filePath.string()),
        std::exception
    );
}

    // Группа №3. Формирование отчёта
// Тест 26. Формирование корректного отчёта
TEST_F(FileManagerTest, WriteValidReport) {
    PortfolioReport report{};

    report.method = AccountingMethod::FIFO;
    report.totalRealizedPnlRub = 4718.0;
    report.taxableBaseRub = 4718.0;
    report.totalFeesRub = 430.0;

    report.closedDeals.push_back({
        "2026-03-20",
        "USD",
        1200.0,
        113800.0,
        109082.0,
        4718.0
    });

    report.balances.push_back({
        "USD",
        300.0,
        92.16,
        28800.0,
        1152.0
    });

    fs::path reportPath =
        testDirectory / "report.txt";

    manager.writeReport(reportPath.string(), report);

    ASSERT_TRUE(fs::exists(reportPath));

    std::ifstream file(reportPath);
    ASSERT_TRUE(file.is_open());

    std::string content(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>()
    );

    EXPECT_NE(
        content.find("Метод учёта: FIFO"),
        std::string::npos
    );

    EXPECT_NE(
        content.find("PnL: 4718.00 RUB"),
        std::string::npos
    );

    EXPECT_NE(
        content.find("Суммарные комиссии: 430.00"),
        std::string::npos
    );

    EXPECT_NE(
        content.find("USD: 300.00"),
        std::string::npos
    );

    EXPECT_NE(
        content.find("оценка: 28800.00"),
        std::string::npos
    );

    EXPECT_NE(
        content.find("переоценка: 1152.00"),
        std::string::npos
    );
}

// Тест 27. Формирование пустого отчёта
TEST_F(FileManagerTest, WriteEmptyReport) {
    PortfolioReport report{};
    report.method = AccountingMethod::LIFO;

    fs::path reportPath =
        testDirectory / "empty_report.txt";

    manager.writeReport(reportPath.string(), report);

    ASSERT_TRUE(fs::exists(reportPath));

    std::ifstream file(reportPath);
    ASSERT_TRUE(file.is_open());

    std::string content(
        (std::istreambuf_iterator<char>(file)),
        std::istreambuf_iterator<char>()
    );

    EXPECT_NE(
        content.find("Метод учёта: LIFO"),
        std::string::npos
    );

    EXPECT_NE(
        content.find(
            "Реализованный финансовый результат: 0.00"
        ),
        std::string::npos
    );

    EXPECT_NE(
        content.find("Суммарные комиссии: 0.00"),
        std::string::npos
    );

    EXPECT_NE(
        content.find("--- Текущие остатки ---"),
        std::string::npos
    );
}

// Тест 28. Ошибка при записи отчёта
TEST_F(FileManagerTest, ReportWriteError) {
    PortfolioReport report{};
    report.method = AccountingMethod::FIFO;

    fs::path invalidPath =
        testDirectory / "nonexistent" / "report.txt";

    EXPECT_THROW(
        manager.writeReport(invalidPath.string(), report),
        std::runtime_error
    );

    EXPECT_FALSE(fs::exists(invalidPath));
}