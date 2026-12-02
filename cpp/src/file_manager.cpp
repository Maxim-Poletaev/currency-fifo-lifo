#include "file_manager.hpp"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace {

std::vector<std::string> splitCsv(const std::string& line) {
    char delim = (line.find(';') != std::string::npos) ? ';' : ',';
    std::vector<std::string> tokens;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, delim)) {
        if (!item.empty() && item.back() == '\r') item.pop_back();
        tokens.push_back(item);
    }
    return tokens;
}

bool isValidDate(const std::string& date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') {
        return false;
    }
    for (size_t i = 0; i < date.size(); ++i) {
        if (i == 4 || i == 7) continue;
        if (!std::isdigit(static_cast<unsigned char>(date[i]))) {
            return false;
        }
    }

    int year = std::stoi(date.substr(0, 4));
    int month = std::stoi(date.substr(5, 2));
    int day = std::stoi(date.substr(8, 2));

    if (year < 1900 || year > 2100 || month < 1 || month > 12 || day < 1) {
        return false;
    }

    int daysInMonth[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    bool isLeap = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    if (isLeap) {
        daysInMonth[2] = 29;
    }

    return day <= daysInMonth[month];
}

double parseStrictDouble(const std::string& str, int lineNumber, const std::string& fieldName) {
    if (str.empty() || std::isspace(static_cast<unsigned char>(str[0]))) {
        throw std::runtime_error("Строка " + std::to_string(lineNumber) +
                                 ": некорректное число в поле '" + fieldName + "'");
    }
    try {
        size_t pos = 0;
        double value = std::stod(str, &pos);
        if (pos != str.size()) {
            throw std::invalid_argument("посторонние символы");
        }
        return value;
    } catch (const std::exception&) {
        throw std::runtime_error("Строка " + std::to_string(lineNumber) +
                                 ": некорректное числовое значение '" + str +
                                 "' в поле '" + fieldName + "'");
    }
}

} // namespace

Transaction FileManager::parseLine(const std::string& line, int lineNumber) const {
    auto cols = splitCsv(line);
    if (cols.size() != 6) {
        throw std::runtime_error("Строка " + std::to_string(lineNumber) +
                                 ": ожидалось 6 колонок, получено " + std::to_string(cols.size()));
    }

    const std::string& date = cols[0];
    if (!isValidDate(date)) {
        throw std::runtime_error("Строка " + std::to_string(lineNumber) +
                                 ": некорректная календарная дата '" + date + "'");
    }

    OperationType opType;
    if (cols[1] == "BUY") {
        opType = OperationType::BUY;
    } else if (cols[1] == "SELL") {
        opType = OperationType::SELL;
    } else {
        throw std::runtime_error("Строка " + std::to_string(lineNumber) +
                                 ": неизвестный тип операции '" + cols[1] + "'");
    }

    if (cols[2].empty()) {
        throw std::runtime_error("Строка " + std::to_string(lineNumber) +
                                 ": не указан код валюты");
    }

    double amount = parseStrictDouble(cols[3], lineNumber, "amount");
    double rate = parseStrictDouble(cols[4], lineNumber, "rate");
    double fee = parseStrictDouble(cols[5], lineNumber, "fee");

    if (amount <= 0.0 || rate <= 0.0 || fee < 0.0) {
        throw std::runtime_error("Строка " + std::to_string(lineNumber) +
                                 ": значения amount и rate должны быть > 0, а fee >= 0");
    }

    return Transaction{date, opType, cols[2], amount, rate, fee};
}

std::vector<Transaction> FileManager::readTransactions(const std::string& filePath) const {
    std::ifstream in(filePath);
    if (!in.is_open()) {
        throw std::runtime_error("FileNotFoundError: не удалось открыть файл " + filePath);
    }
    std::vector<Transaction> result;
    std::string line;
    int lineNum = 0;
    while (std::getline(in, line)) {
        ++lineNum;
        if (lineNum == 1 || line.empty()) continue;
        result.push_back(parseLine(line, lineNum));
    }

    std::stable_sort(result.begin(), result.end(), [](const Transaction& a, const Transaction& b) {
        return a.date < b.date;
    });
    return result;
}

std::map<std::string, double> FileManager::readCurrentRates(const std::string& filePath) const {
    std::ifstream in(filePath);
    if (!in.is_open()) {
        throw std::runtime_error("FileNotFoundError: не удалось открыть файл " + filePath);
    }
    std::map<std::string, double> rates;
    std::string line;
    int lineNum = 0;
    while (std::getline(in, line)) {
        ++lineNum;
        if (lineNum == 1 || line.empty()) continue;
        auto cols = splitCsv(line);
        if (cols.size() != 2 || cols[0].empty()) {
            throw std::runtime_error("Строка " + std::to_string(lineNum) +
                                     ": неверный формат справочника курсов");
        }
        double rate = parseStrictDouble(cols[1], lineNum, "rate");
        if (rate <= 0.0) {
            throw std::runtime_error("Строка " + std::to_string(lineNum) +
                                     ": курс валюты должен быть больше 0");
        }
        rates[cols[0]] = rate;
    }
    return rates;
}

void FileManager::writeReport(const std::string& filePath, const PortfolioReport& report) const {
    std::ofstream out(filePath);
    if (!out.is_open()) {
        throw std::runtime_error("Ошибка записи отчёта в файл " + filePath);
    }
    out << std::fixed << std::setprecision(2);
    out << "Метод учёта: " << (report.method == AccountingMethod::FIFO ? "FIFO" : "LIFO") << "\n\n";
    out << "--- Закрытые сделки ---\n";
    for (const auto& d : report.closedDeals) {
        out << d.sellDate << " | " << d.currency << " | Кол-во: " << d.soldAmount
            << " | Выручка: " << d.netProceedsRub << " | Себест.: " << d.matchedCostRub
            << " | PnL: " << d.pnlRub << " RUB\n";
    }
    out << "\n--- Итоги за период ---\n";
    out << "Реализованный финансовый результат: " << report.totalRealizedPnlRub << " RUB\n";
    out << "Налогооблагаемая база (сальдированная): " << report.taxableBaseRub << " RUB\n";
    out << "Суммарные комиссии: " << report.totalFeesRub << " RUB\n\n";
    out << "--- Текущие остатки ---\n";
    for (const auto& b : report.balances) {
        out << b.currency << ": " << b.totalAmount << " (ср. цена: " << b.weightedAvgCostRub
            << ", оценка: " << b.currentValueRub << " RUB, переоценка: " << b.unrealizedPnlRub << " RUB)\n";
    }
}