package currency

import org.junit.jupiter.api.Test
import org.junit.jupiter.api.Assertions.*

class PortfolioCalculatorTest {

    private val eps = 1e-6

    // Тест 1. Покупка валюты
    @Test
    fun buyCurrency() {
        val calculator = PortfolioCalculator(
            AccountingMethod.FIFO
        )

        calculator.processTransactions(
            listOf(
                Transaction(
                    "2026-01-10", OperationType.BUY,
                    "USD", 100.0, 80.0, 100.0
                )
            )
        )

        val report = calculator.buildReport(
            mapOf("USD" to 90.0)
        )

        assertEquals(1, report.balances.size)

        val balance = report.balances[0]

        assertEquals("USD", balance.currency)
        assertEquals(100.0, balance.totalAmount, eps)
        assertEquals(81.0, balance.weightedAvgCostRub, eps)
        assertEquals(9000.0, balance.currentValueRub, eps)
        assertEquals(900.0, balance.unrealizedPnlRub, eps)
        assertEquals(100.0, report.totalFeesRub, eps)
    }

    // Тест 2. Расчёт методом FIFO
    @Test
    fun fifoCalculation() {
        val calculator = PortfolioCalculator(
            AccountingMethod.FIFO
        )

        calculator.processTransactions(
            listOf(
                Transaction(
                    "2026-01-10", OperationType.BUY,
                    "USD", 1000.0, 90.50, 150.0
                ),
                Transaction(
                    "2026-02-15", OperationType.BUY,
                    "USD", 500.0, 92.0, 80.0
                ),
                Transaction(
                    "2026-03-20", OperationType.SELL,
                    "USD", 1200.0, 95.0, 200.0
                )
            )
        )

        val report = calculator.buildReport(
            mapOf("USD" to 96.0)
        )

        assertEquals(1, report.closedDeals.size)
        assertEquals(1, report.balances.size)

        assertEquals(
            109082.0,
            report.closedDeals[0].matchedCostRub, eps
        )
        assertEquals(4718.0, report.totalRealizedPnlRub, eps)
        assertEquals(300.0, report.balances[0].totalAmount, eps)
        assertEquals(
            1152.0,
            report.balances[0].unrealizedPnlRub, eps
        )
        assertEquals(430.0, report.totalFeesRub, eps)
    }

    // Тест 3. Расчёт методом LIFO
    @Test
    fun lifoCalculation() {
        val calculator = PortfolioCalculator(
            AccountingMethod.LIFO
        )

        calculator.processTransactions(
            listOf(
                Transaction(
                    "2026-01-10", OperationType.BUY,
                    "USD", 1000.0, 90.50, 150.0
                ),
                Transaction(
                    "2026-02-15", OperationType.BUY,
                    "USD", 500.0, 92.0, 80.0
                ),
                Transaction(
                    "2026-03-20", OperationType.SELL,
                    "USD", 1200.0, 95.0, 200.0
                )
            )
        )

        val report = calculator.buildReport(
            mapOf("USD" to 96.0)
        )

        assertEquals(1, report.closedDeals.size)
        assertEquals(1, report.balances.size)

        assertEquals(
            109535.0,
            report.closedDeals[0].matchedCostRub, eps
        )
        assertEquals(4265.0, report.totalRealizedPnlRub, eps)
        assertEquals(300.0, report.balances[0].totalAmount, eps)
        assertEquals(
            1605.0,
            report.balances[0].unrealizedPnlRub, eps
        )
        assertEquals(430.0, report.totalFeesRub, eps)
    }

    // Тест 4. Продажа всего остатка
    @Test
    fun sellEntireBalance() {
        val calculator = PortfolioCalculator(
            AccountingMethod.FIFO
        )

        calculator.processTransactions(
            listOf(
                Transaction(
                    "2026-01-10", OperationType.BUY,
                    "USD", 100.0, 80.0, 0.0
                ),
                Transaction(
                    "2026-02-10", OperationType.SELL,
                    "USD", 100.0, 90.0, 0.0
                )
            )
        )

        val report = calculator.buildReport(
            mapOf("USD" to 95.0)
        )

        assertTrue(report.balances.isEmpty())
        assertEquals(1, report.closedDeals.size)
        assertEquals(1000.0, report.totalRealizedPnlRub, eps)
    }

    // Тест 5. Продажа из трёх партий по FIFO
    @Test
    fun sellAcrossThreeLotsFifo() {
        val calculator = PortfolioCalculator(
            AccountingMethod.FIFO
        )

        calculator.processTransactions(
            listOf(
                Transaction(
                    "2026-01-10", OperationType.BUY,
                    "USD", 100.0, 80.0, 0.0
                ),
                Transaction(
                    "2026-01-20", OperationType.BUY,
                    "USD", 100.0, 85.0, 0.0
                ),
                Transaction(
                    "2026-02-10", OperationType.BUY,
                    "USD", 100.0, 90.0, 0.0
                ),
                Transaction(
                    "2026-03-10", OperationType.SELL,
                    "USD", 250.0, 100.0, 0.0
                )
            )
        )

        val report = calculator.buildReport(
            mapOf("USD" to 100.0)
        )

        assertEquals(1, report.closedDeals.size)
        assertEquals(1, report.balances.size)

        assertEquals(
            21000.0,
            report.closedDeals[0].matchedCostRub, eps
        )
        assertEquals(4000.0, report.totalRealizedPnlRub, eps)
        assertEquals(50.0, report.balances[0].totalAmount, eps)
        assertEquals(
            90.0,
            report.balances[0].weightedAvgCostRub, eps
        )
    }

    // Тест 6. Продажа из трёх партий по LIFO
    @Test
    fun sellAcrossThreeLotsLifo() {
        val calculator = PortfolioCalculator(
            AccountingMethod.LIFO
        )

        calculator.processTransactions(
            listOf(
                Transaction(
                    "2026-01-10", OperationType.BUY,
                    "USD", 100.0, 80.0, 0.0
                ),
                Transaction(
                    "2026-01-20", OperationType.BUY,
                    "USD", 100.0, 85.0, 0.0
                ),
                Transaction(
                    "2026-02-10", OperationType.BUY,
                    "USD", 100.0, 90.0, 0.0
                ),
                Transaction(
                    "2026-03-10", OperationType.SELL,
                    "USD", 250.0, 100.0, 0.0
                )
            )
        )

        val report = calculator.buildReport(
            mapOf("USD" to 100.0)
        )

        assertEquals(1, report.closedDeals.size)
        assertEquals(1, report.balances.size)

        assertEquals(
            21500.0,
            report.closedDeals[0].matchedCostRub, eps
        )
        assertEquals(3500.0, report.totalRealizedPnlRub, eps)
        assertEquals(50.0, report.balances[0].totalAmount, eps)
        assertEquals(
            80.0,
            report.balances[0].weightedAvgCostRub, eps
        )
    }

    // Тест 7. Недостаточно средств
    @Test
    fun insufficientFunds() {
        val calculator = PortfolioCalculator(
            AccountingMethod.FIFO
        )

        calculator.processTransactions(
            listOf(
                Transaction(
                    "2026-01-10", OperationType.BUY,
                    "USD", 100.0, 80.0, 0.0
                )
            )
        )

        assertThrows(IllegalStateException::class.java) {
            calculator.processTransactions(
                listOf(
                    Transaction(
                        "2026-02-10", OperationType.SELL,
                        "USD", 101.0, 90.0, 0.0
                    )
                )
            )
        }

        val report = calculator.buildReport(
            mapOf("USD" to 90.0)
        )

        assertEquals(1, report.balances.size)
        assertEquals(
            100.0, report.balances[0].totalAmount, eps
        )
        assertTrue(report.closedDeals.isEmpty())
        assertEquals(0.0, report.totalRealizedPnlRub, eps)
    }

    // Тест 8. Продажа без предварительной покупки
    @Test
    fun sellWithoutBuying() {
        val calculator = PortfolioCalculator(
            AccountingMethod.FIFO
        )

        assertThrows(IllegalStateException::class.java) {
            calculator.processTransactions(
                listOf(
                    Transaction(
                        "2026-01-10", OperationType.SELL,
                        "USD", 50.0, 90.0, 0.0
                    )
                )
            )
        }

        val report = calculator.buildReport(emptyMap())

        assertTrue(report.balances.isEmpty())
        assertTrue(report.closedDeals.isEmpty())
        assertEquals(0.0, report.totalRealizedPnlRub, eps)
    }

    // Тест 9. Пустая история операций
    @Test
    fun emptyTransactions() {
        val calculator = PortfolioCalculator(
            AccountingMethod.FIFO
        )

        calculator.processTransactions(emptyList())

        val report = calculator.buildReport(emptyMap())

        assertTrue(report.balances.isEmpty())
        assertTrue(report.closedDeals.isEmpty())

        assertEquals(0.0, report.totalRealizedPnlRub, eps)
        assertEquals(0.0, report.totalFeesRub, eps)
        assertEquals(0.0, report.taxableBaseRub, eps)
    }

    // Тест 10. Нулевая комиссия
    @Test
    fun zeroCommission() {
        val calculator = PortfolioCalculator(
            AccountingMethod.FIFO
        )

        calculator.processTransactions(
            listOf(
                Transaction(
                    "2026-01-10", OperationType.BUY,
                    "USD", 200.0, 80.0, 0.0
                ),
                Transaction(
                    "2026-02-10", OperationType.SELL,
                    "USD", 100.0, 90.0, 0.0
                )
            )
        )

        val report = calculator.buildReport(
            mapOf("USD" to 90.0)
        )

        assertEquals(1, report.balances.size)

        assertEquals(0.0, report.totalFeesRub, eps)
        assertEquals(1000.0, report.totalRealizedPnlRub, eps)
        assertEquals(100.0, report.balances[0].totalAmount, eps)
        assertEquals(
            80.0, report.balances[0].weightedAvgCostRub, eps
        )
    }

    // Тест 11. Дробные объёмы валюты
    @Test
    fun fractionalAmount() {
        val calculator = PortfolioCalculator(
            AccountingMethod.FIFO
        )

        calculator.processTransactions(
            listOf(
                Transaction(
                    "2026-01-10", OperationType.BUY,
                    "USD", 0.03, 80.0, 0.0
                ),
                Transaction(
                    "2026-02-10", OperationType.SELL,
                    "USD", 0.01, 100.0, 0.0
                )
            )
        )

        val report = calculator.buildReport(
            mapOf("USD" to 100.0)
        )

        assertEquals(1, report.balances.size)

        assertEquals(0.20, report.totalRealizedPnlRub, eps)
        assertEquals(0.02, report.balances[0].totalAmount, eps)
        assertEquals(
            2.0, report.balances[0].currentValueRub, eps
        )
        assertEquals(
            0.40, report.balances[0].unrealizedPnlRub, eps
        )
    }

    // Тест 12. Независимый учёт нескольких валют
    @Test
    fun multipleCurrencies() {
        val calculator = PortfolioCalculator(
            AccountingMethod.FIFO
        )

        calculator.processTransactions(
            listOf(
                Transaction(
                    "2026-01-10", OperationType.BUY,
                    "USD", 100.0, 80.0, 0.0
                ),
                Transaction(
                    "2026-01-20", OperationType.BUY,
                    "EUR", 200.0, 90.0, 0.0
                ),
                Transaction(
                    "2026-02-10", OperationType.SELL,
                    "USD", 50.0, 100.0, 0.0
                )
            )
        )

        val report = calculator.buildReport(
            mapOf(
                "USD" to 100.0,
                "EUR" to 95.0
            )
        )

        assertEquals(2, report.balances.size)
        assertEquals(1, report.closedDeals.size)

        val balances = report.balances.associateBy {
            it.currency
        }

        val usd = balances.getValue("USD")
        val eur = balances.getValue("EUR")

        assertEquals(50.0, usd.totalAmount, eps)
        assertEquals(5000.0, usd.currentValueRub, eps)

        assertEquals(200.0, eur.totalAmount, eps)
        assertEquals(19000.0, eur.currentValueRub, eps)

        assertEquals(1000.0, report.totalRealizedPnlRub, eps)
    }

    // Тест 13. Округление финансового результата
    @Test
    fun roundingHalfCent() {
        val calculator = PortfolioCalculator(
            AccountingMethod.FIFO
        )

        calculator.processTransactions(
            listOf(
                Transaction(
                    "2026-01-10", OperationType.BUY,
                    "USD", 1.0, 80.0, 0.0
                ),
                Transaction(
                    "2026-02-10", OperationType.SELL,
                    "USD", 1.0, 80.125, 0.0
                )
            )
        )

        val report = calculator.buildReport(emptyMap())

        assertEquals(
            0.13, report.totalRealizedPnlRub, eps
        )
    }

    // Тест 14. Сальдирование прибыли и убытков
    @Test
    fun taxBaseNetting() {
        val calculator = PortfolioCalculator(
            AccountingMethod.FIFO
        )

        calculator.processTransactions(
            listOf(
                Transaction(
                    "2026-01-10", OperationType.BUY,
                    "USD", 100.0, 80.0, 0.0
                ),
                Transaction(
                    "2026-01-20", OperationType.SELL,
                    "USD", 100.0, 90.0, 0.0
                ),
                Transaction(
                    "2026-02-10", OperationType.BUY,
                    "USD", 100.0, 80.0, 0.0
                ),
                Transaction(
                    "2026-02-20", OperationType.SELL,
                    "USD", 100.0, 76.0, 0.0
                )
            )
        )

        val report = calculator.buildReport(emptyMap())

        assertEquals(2, report.closedDeals.size)

        assertEquals(
            600.0, report.totalRealizedPnlRub, eps
        )

        assertEquals(
            600.0, report.taxableBaseRub, eps
        )
    }
}