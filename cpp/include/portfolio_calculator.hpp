#pragma once
#include "models.hpp"
#include <deque>
#include <map>

class PortfolioCalculator {
public:
    explicit PortfolioCalculator(AccountingMethod method);

    void processTransactions(const std::vector<Transaction>& transactions);
    PortfolioReport buildReport(const std::map<std::string, double>& currentRates) const;

private:
    AccountingMethod method_;
    std::map<std::string, std::deque<Lot>> openLots_;
    std::vector<ClosedDeal> closedDeals_;
    double totalFeesRub_ = 0.0;

    void processBuy(const Transaction& tx);
    void processSell(const Transaction& tx);
    CurrencyBalance calculateBalance(const std::string& currency,
                                     const std::deque<Lot>& lots,
                                     double currentRate) const;
};