#include "portfolio_calculator.hpp"
#include <cmath>
#include <stdexcept>

namespace {
constexpr double EPS = 1e-9;
double round2(double val) { return std::round(val * 100.0) / 100.0; }
} // namespace

PortfolioCalculator::PortfolioCalculator(AccountingMethod method) : method_(method) {}

void PortfolioCalculator::processTransactions(const std::vector<Transaction>& transactions) {
    for (const auto& tx : transactions) {
        if (tx.currency == "RUB") {
            throw std::invalid_argument("Базовая валюта RUB не подлежит партионному учёту");
        }
        if (tx.type == OperationType::BUY) {
            processBuy(tx);
        } else {
            processSell(tx);
        }
    }
}

void PortfolioCalculator::processBuy(const Transaction& tx) {
    double totalCost = tx.amount * tx.rate + tx.fee;
    double unitCost = totalCost / tx.amount;
    openLots_[tx.currency].push_back(Lot{tx.date, tx.amount, unitCost});
    totalFeesRub_ += tx.fee;
}

void PortfolioCalculator::processSell(const Transaction& tx) {
    auto& lots = openLots_[tx.currency];
    double available = 0.0;
    for (const auto& lot : lots) available += lot.remainingAmount;

    if (tx.amount - available > EPS) {
        throw std::runtime_error("InsufficientFunds: недостаточно валюты " + tx.currency +
                                 " на дату " + tx.date);
    }

    double toSell = tx.amount;
    double matchedCost = 0.0;

    while (toSell > EPS && !lots.empty()) {
        Lot& currentLot = (method_ == AccountingMethod::FIFO) ? lots.front() : lots.back();
        double consumed = std::min(toSell, currentLot.remainingAmount);

        matchedCost += consumed * currentLot.unitCostRub;
        currentLot.remainingAmount -= consumed;
        toSell -= consumed;

        if (currentLot.remainingAmount <= EPS) {
            if (method_ == AccountingMethod::FIFO) lots.pop_front();
            else lots.pop_back();
        }
    }

    double netProceeds = tx.amount * tx.rate - tx.fee;
    double pnl = netProceeds - matchedCost;
    totalFeesRub_ += tx.fee;

    closedDeals_.push_back(ClosedDeal{
        tx.date, tx.currency, tx.amount,
        round2(netProceeds), round2(matchedCost), round2(pnl)
    });
}

CurrencyBalance PortfolioCalculator::calculateBalance(const std::string& currency,
                                                      const std::deque<Lot>& lots,
                                                      double currentRate) const {
    double totalQty = 0.0;
    double totalCost = 0.0;
    for (const auto& lot : lots) {
        totalQty += lot.remainingAmount;
        totalCost += lot.remainingAmount * lot.unitCostRub;
    }
    double avgCost = (totalQty > EPS) ? (totalCost / totalQty) : 0.0;
    double currentVal = totalQty * currentRate;
    return CurrencyBalance{
        currency, round2(totalQty), round2(avgCost),
        round2(currentVal), round2(currentVal - totalCost)
    };
}

PortfolioReport PortfolioCalculator::buildReport(const std::map<std::string, double>& currentRates) const {
    PortfolioReport report;
    report.method = method_;
    report.closedDeals = closedDeals_;
    report.totalFeesRub = round2(totalFeesRub_);

    double realizedSum = 0.0;
    double taxBase = 0.0;
    for (const auto& deal : closedDeals_) {
        realizedSum += deal.pnlRub;
        if (deal.pnlRub > 0.0) taxBase += deal.pnlRub;
    }
    report.totalRealizedPnlRub = round2(realizedSum);
    report.taxableBaseRub = round2(taxBase);

    for (const auto& [currency, lots] : openLots_) {
        if (lots.empty()) continue;
        auto it = currentRates.find(currency);
        if (it == currentRates.end()) {
            throw std::runtime_error("Не задан текущий курс для валюты: " + currency);
        }
        report.balances.push_back(calculateBalance(currency, lots, it->second));
    }
    return report;
}