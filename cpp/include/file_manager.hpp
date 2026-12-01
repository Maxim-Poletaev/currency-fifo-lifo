#pragma once
#include "models.hpp"
#include <map>
#include <string>
#include <vector>

class FileManager {
public:
    std::vector<Transaction> readTransactions(const std::string& filePath) const;
    std::map<std::string, double> readCurrentRates(const std::string& filePath) const;
    void writeReport(const std::string& filePath, const PortfolioReport& report) const;

private:
    Transaction parseAndValidateLine(const std::string& line,
                                     int lineNumber,
                                     const std::string& prevDate) const;
};