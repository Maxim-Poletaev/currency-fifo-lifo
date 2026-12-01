#include "file_manager.hpp"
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
} // namespace

Transaction FileManager::parseAndValidateLine(const std::string& line,
                                              int lineNumber,
                                              const std::string& prevDate) const {
    auto cols = splitCsv(line);
    if (cols.size() != 6) {
        throw std::runtime_error("Ошибка формата в строке " + std::to_string(lineNumber));
    }
    const std::string& date = cols[0];
    if (date.size() != 10 || date[4] != '-' || date[7] != '-') {
        throw std::runtime_error("Некорректная дата в строке " + std::to_string(lineNumber));
    }
    if (!prevDate.empty() && date < prevDate) {
        throw std::runtime_error("Нарушена хронология в строке " + std::to_string(lineNumber));
    }

    OperationType opType;
    if (cols[1] == "BUY") opType = OperationType::BUY;
    else if (cols[1] == "SELL") opType = OperationType::SELL;
    else throw std::runtime_error("Неизвестный тип операции в строке " + std::to_string(lineNumber));

    double amount = std::stod(cols[3]);
    double rate = std::stod(cols[4]);
    double fee = std::stod(cols[5]);
    if (cols[2].empty() || amount <= 0.0 || rate <= 0.0 || fee < 0.0) {
        throw std::runtime_error("Некорректные числовые поля в строке " + std::to_string(lineNumber));
    }
    return Transaction{date, opType, cols[2], amount, rate, fee};
}

std::vector<Transaction> FileManager::readTransactions(const std::string& filePath) const {
    std::ifstream in(filePath);
    if (!in.is_open()) {
        throw std::runtime_error("FileNotFoundError: не удалось открыть " + filePath);
    }
    std::vector<Transaction> result;
    std::string line, prevDate;
    int lineNum = 0;
    while (std::getline(in, line)) {
        ++lineNum;
        if (lineNum == 1 || line.empty()) continue; // Пропуск заголовка
        Transaction tx = parseAndValidateLine(line, lineNum, prevDate);
        prevDate = tx.date;
        result.push_back(tx);
    }
    return result;
}

std::map<std::string, double> FileManager::readCurrentRates(const std::string& filePath) const {
    std::ifstream in(filePath);
    if (!in.is_open()) {
        throw std::runtime_error("FileNotFoundError: не удалось открыть " + filePath);
    }
    std::map<std::string, double> rates;
    std::string line;
    int lineNum = 0;
    while (std::getline(in, line)) {
        ++lineNum;
        if (lineNum == 1 || line.empty()) continue;
        auto cols = splitCsv(line);
        if (cols.size() != 2 || std::stod(cols[1]) <= 0.0) {
            throw std::runtime_error("Ошибка в файле курсов, строка " + std::to_string(lineNum));
        }
        rates[cols[0]] = std::stod(cols[1]);
    }
    return rates;
}

void FileManager::writeReport(const std::string& filePath, const PortfolioReport& report) const {
    std::ofstream out(filePath);
    if (!out.is_open()) {
        throw std::runtime_error("Ошибка записи отчёта в " + filePath);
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
    out << "Налогооблагаемая база: " << report.taxableBaseRub << " RUB\n";
    out << "Суммарные комиссии: " << report.totalFeesRub << " RUB\n\n";
    out << "--- Текущие остатки ---\n";
    for (const auto& b : report.balances) {
        out << b.currency << ": " << b.totalAmount << " (ср. цена: " << b.weightedAvgCostRub
            << ", оценка: " << b.currentValueRub << " RUB, переоценка: " << b.unrealizedPnlRub << " RUB)\n";
    }
}