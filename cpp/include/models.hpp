#pragma once
#include <string>
#include <vector>

enum class OperationType { BUY, SELL };
enum class AccountingMethod { FIFO, LIFO };

struct Transaction {
    std::string date;       // Формат YYYY-MM-DD
    OperationType type;
    std::string currency;
    double amount;
    double rate;
    double fee;
};

struct Lot {
    std::string buyDate;
    double remainingAmount;
    double unitCostRub;
};

struct ClosedDeal {
    std::string sellDate;
    std::string currency;
    double soldAmount;
    double netProceedsRub;
    double matchedCostRub;
    double pnlRub;
};

struct CurrencyBalance {
    std::string currency;
    double totalAmount;
    double weightedAvgCostRub;
    double currentValueRub;
    double unrealizedPnlRub;
};

struct PortfolioReport {
    AccountingMethod method;
    std::vector<ClosedDeal> closedDeals;
    std::vector<CurrencyBalance> balances;
    double totalRealizedPnlRub = 0.0;
    double taxableBaseRub = 0.0;
    double totalFeesRub = 0.0;
};