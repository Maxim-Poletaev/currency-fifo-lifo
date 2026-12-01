package currency

import kotlin.math.min
import kotlin.math.round

private const val EPS = 1e-9
private fun Double.round2(): Double = round(this * 100.0) / 100.0

class PortfolioCalculator(private val method: AccountingMethod) {

    private val openLots = mutableMapOf<String, ArrayDeque<Lot>>()
    private val closedDeals = mutableListOf<ClosedDeal>()
    private var totalFeesRub = 0.0

    fun processTransactions(transactions: List<Transaction>) {
        for (tx in transactions) {
            require(tx.currency != "RUB") {
                "Базовая валюта RUB не подлежит партионному учёту"
            }
            when (tx.type) {
                OperationType.BUY -> processBuy(tx)
                OperationType.SELL -> processSell(tx)
            }
        }
    }

    private fun processBuy(tx: Transaction) {
        val totalCost = tx.amount * tx.rate + tx.fee
        val unitCost = totalCost / tx.amount
        val queue = openLots.getOrPut(tx.currency) { ArrayDeque() }
        queue.addLast(Lot(tx.date, tx.amount, unitCost))
        totalFeesRub += tx.fee
    }

    private fun processSell(tx: Transaction) {
        val lots = openLots[tx.currency] ?: ArrayDeque()
        val available = lots.sumOf { it.remainingAmount }

        if (tx.amount - available > EPS) {
            throw IllegalStateException(
                "InsufficientFunds: недостаточно валюты ${tx.currency} на дату ${tx.date}"
            )
        }

        var toSell = tx.amount
        var matchedCost = 0.0

        while (toSell > EPS && lots.isNotEmpty()) {
            val currentLot = if (method == AccountingMethod.FIFO) lots.first() else lots.last()
            val consumed = min(toSell, currentLot.remainingAmount)

            matchedCost += consumed * currentLot.unitCostRub
            currentLot.remainingAmount -= consumed
            toSell -= consumed

            if (currentLot.remainingAmount <= EPS) {
                if (method == AccountingMethod.FIFO) lots.removeFirst() else lots.removeLast()
            }
        }

        val netProceeds = tx.amount * tx.rate - tx.fee
        val pnl = netProceeds - matchedCost
        totalFeesRub += tx.fee

        closedDeals.add(
            ClosedDeal(
                sellDate = tx.date,
                currency = tx.currency,
                soldAmount = tx.amount,
                netProceedsRub = netProceeds.round2(),
                matchedCostRub = matchedCost.round2(),
                pnlRub = pnl.round2()
            )
        )
    }

    private fun calculateBalance(
        currency: String,
        lots: ArrayDeque<Lot>,
        currentRate: Double
    ): CurrencyBalance {
        val totalQty = lots.sumOf { it.remainingAmount }
        val totalCost = lots.sumOf { it.remainingAmount * it.unitCostRub }
        val avgCost = if (totalQty > EPS) totalCost / totalQty else 0.0
        val currentVal = totalQty * currentRate

        return CurrencyBalance(
            currency = currency,
            totalAmount = totalQty.round2(),
            weightedAvgCostRub = avgCost.round2(),
            currentValueRub = currentVal.round2(),
            unrealizedPnlRub = (currentVal - totalCost).round2()
        )
    }

    fun buildReport(currentRates: Map<String, Double>): PortfolioReport {
        val realizedSum = closedDeals.sumOf { it.pnlRub }
        val taxBase = closedDeals.filter { it.pnlRub > 0.0 }.sumOf { it.pnlRub }

        val balances = openLots
            .filterValues { it.isNotEmpty() }
            .map { (currency, lots) ->
                val rate = currentRates[currency]
                    ?: throw IllegalStateException("Не задан текущий курс для валюты: $currency")
                calculateBalance(currency, lots, rate)
            }

        return PortfolioReport(
            method = method,
            closedDeals = closedDeals.toList(),
            balances = balances,
            totalRealizedPnlRub = realizedSum.round2(),
            taxableBaseRub = taxBase.round2(),
            totalFeesRub = totalFeesRub.round2()
        )
    }
}