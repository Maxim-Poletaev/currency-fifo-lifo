package currency

enum class OperationType { BUY, SELL }
enum class AccountingMethod { FIFO, LIFO }

data class Transaction(
    val date: String,       // Формат YYYY-MM-DD
    val type: OperationType,
    val currency: String,
    val amount: Double,
    val rate: Double,
    val fee: Double
)

data class Lot(
    val buyDate: String,
    var remainingAmount: Double,
    val unitCostRub: Double
)

data class ClosedDeal(
    val sellDate: String,
    val currency: String,
    val soldAmount: Double,
    val netProceedsRub: Double,
    val matchedCostRub: Double,
    val pnlRub: Double
)

data class CurrencyBalance(
    val currency: String,
    val totalAmount: Double,
    val weightedAvgCostRub: Double,
    val currentValueRub: Double,
    val unrealizedPnlRub: Double
)

data class PortfolioReport(
    val method: AccountingMethod,
    val closedDeals: List<ClosedDeal>,
    val balances: List<CurrencyBalance>,
    val totalRealizedPnlRub: Double,
    val taxableBaseRub: Double,
    val totalFeesRub: Double
)