package currency

import org.junit.jupiter.api.Test
import org.junit.jupiter.api.Assertions.*
import org.junit.jupiter.api.io.TempDir
import java.io.FileNotFoundException
import java.io.IOException
import java.nio.file.Path

class FileManagerTest {

    @TempDir
    lateinit var testDirectory: Path

    private val manager = FileManager()
    private val eps = 1e-6

    private fun createCsv(content: String): String {
        val file = testDirectory
            .resolve("input.csv").toFile()

        file.writeText(content, Charsets.UTF_8)

        return file.absolutePath
    }

    private fun createTransactions(vararg rows: String): String {
        return createCsv(
            (listOf("date,type,currency,amount,rate,fee") +
                rows.toList()).joinToString("\n") + "\n"
        )
    }

    private fun createRates(vararg rows: String): String {
        return createCsv(
            (listOf("currency,rate") +
                rows.toList()).joinToString("\n") + "\n"
        )
    }

    private fun assertInvalidTransaction(row: String) {
        val path = createTransactions(row)

        assertThrows(IllegalArgumentException::class.java) {
            manager.readTransactions(path)
        }
    }

    private fun assertInvalidRate(row: String) {
        val path = createRates(row)

        assertThrows(IllegalArgumentException::class.java) {
            manager.readCurrentRates(path)
        }
    }

        //Первые 11 стандартных тестов
    // Тест 1. Корректный CSV
    @Test
    fun readValidCsv() {
        val path = createTransactions(
            "2026-01-10,BUY,USD,100,80,10",
            "2026-02-10,SELL,USD,50,90,5"
        )

        val transactions = manager.readTransactions(path)

        assertEquals(2, transactions.size)
        assertEquals("USD", transactions[0].currency)
        assertEquals(OperationType.BUY, transactions[0].type)
        assertEquals(OperationType.SELL, transactions[1].type)

        assertEquals(100.0, transactions[0].amount, eps)
        assertEquals(80.0, transactions[0].rate, eps)
        assertEquals(10.0, transactions[0].fee, eps)
    }

    // Тест 2. Разделитель — точка с запятой
    @Test
    fun semicolonDelimiter() {
        val path = createCsv(
            "date;type;currency;amount;rate;fee\n" +
            "2026-01-10;BUY;USD;100;80;0\n"
        )

        val transactions = manager.readTransactions(path)

        assertEquals(1, transactions.size)
        assertEquals("USD", transactions[0].currency)
        assertEquals(100.0, transactions[0].amount, eps)
    }

    // Тест 3. Пустой CSV
    @Test
    fun emptyCsv() {
        val path = createTransactions()

        assertTrue(
            manager.readTransactions(path).isEmpty()
        )
    }

    // Тест 4. Файл не существует
    @Test
    fun fileNotFound() {
        val path = testDirectory
            .resolve("missing.csv").toString()

        assertThrows(FileNotFoundException::class.java) {
            manager.readTransactions(path)
        }
    }

    // Тест 5. Отрицательное количество
    @Test
    fun negativeAmount() {
        assertInvalidTransaction(
            "2026-01-10,BUY,USD,-100,80,0"
        )
    }

    // Тест 6. Нулевое количество
    @Test
    fun zeroAmount() {
        assertInvalidTransaction(
            "2026-01-10,BUY,USD,0,80,0"
        )
    }

    // Тест 7. Отрицательный курс
    @Test
    fun negativeRate() {
        assertInvalidTransaction(
            "2026-01-10,BUY,USD,100,-80,0"
        )
    }

    // Тест 8. Отрицательная комиссия
    @Test
    fun negativeFee() {
        assertInvalidTransaction(
            "2026-01-10,BUY,USD,100,80,-10"
        )
    }

    // Тест 9. Неизвестный тип операции
    @Test
    fun unknownOperationType() {
        assertInvalidTransaction(
            "2026-01-10,TRANSFER,USD,100,80,0"
        )
    }

    // Тест 10. Нарушение хронологии
    @Test
    fun incorrectChronology() {
        val path = createTransactions(
            "2026-02-10,BUY,USD,100,80,0",
            "2026-01-10,BUY,USD,100,90,0"
        )

        assertThrows(IllegalArgumentException::class.java) {
            manager.readTransactions(path)
        }
    }

    // Тест 11. Неправильное количество столбцов
    @Test
    fun invalidColumnCount() {
        assertInvalidTransaction(
            "2026-01-10,BUY,USD,100"
        )
    }

        // Проверка ранее обнаруженных дефектов
    // Тест 12. Несуществующая календарная дата
    @Test
    fun invalidCalendarDate() {
        assertInvalidTransaction(
            "2026-99-99,BUY,USD,100,80,0"
        )
    }

    // Тест 13. Посторонние символы в числе
    @Test
    fun invalidNumericSuffix() {
        assertInvalidTransaction(
            "2026-01-10,BUY,USD,100abc,80,0"
        )
    }

    // Тест 14. Неопределённое числовое значение
    @Test
    fun nanAmount() {
        assertInvalidTransaction(
            "2026-01-10,BUY,USD,nan,80,0"
        )

        assertInvalidTransaction(
            "2026-01-10,BUY,USD,NaN,80,0"
        )
    }

    // Тест 15. Номер строки в сообщении об ошибке
    @Test
    fun errorContainsLineNumber() {
        val path = createTransactions(
            "2026-01-10,BUY,USD,abc,80,0"
        )

        val exception = assertThrows(
            IllegalArgumentException::class.java
        ) {
            manager.readTransactions(path)
        }

        val message = exception.message.orEmpty()

        assertTrue(
            Regex(
                """строк[ае]\s+2\b""",
                RegexOption.IGNORE_CASE
            ).containsMatchIn(message),
            "Actual error: $message"
        )
    }

        // Стандартные сценарии
    // Тест 16. Корректные курсы валют
    @Test
    fun readValidRates() {
        val path = createRates(
            "USD,96.00",
            "EUR,105.00",
            "CNY,13.50"
        )

        val rates = manager.readCurrentRates(path)

        assertEquals(3, rates.size)
        assertEquals(96.0, rates.getValue("USD"), eps)
        assertEquals(105.0, rates.getValue("EUR"), eps)
        assertEquals(13.5, rates.getValue("CNY"), eps)
    }

    // Тест 17. Разделитель — точка с запятой
    @Test
    fun ratesSemicolonDelimiter() {
        val path = createCsv(
            "currency;rate\n" +
            "USD;96.00\n" +
            "EUR;105.00\n"
        )

        val rates = manager.readCurrentRates(path)

        assertEquals(2, rates.size)
        assertEquals(96.0, rates.getValue("USD"), eps)
        assertEquals(105.0, rates.getValue("EUR"), eps)
    }

    // Тест 18. Пустой справочник
    @Test
    fun emptyRatesFile() {
        val path = createRates()

        assertTrue(
            manager.readCurrentRates(path).isEmpty()
        )
    }

    // Тест 19. Файл курсов не существует
    @Test
    fun ratesFileNotFound() {
        val path = testDirectory
            .resolve("missing_rates.csv").toString()

        assertThrows(FileNotFoundException::class.java) {
            manager.readCurrentRates(path)
        }
    }

    // Тест 20. Отрицательный курс
    @Test
    fun negativeCurrencyRate() {
        assertInvalidRate("USD,-96.00")
    }

    // Тест 21. Нулевой курс
    @Test
    fun zeroCurrencyRate() {
        assertInvalidRate("USD,0")
    }

        // Некорректные курсы валют
        // Тест 22. Посторонние символы в курсе
    @Test
    fun invalidRateSuffix() {
        assertInvalidRate("USD,96abc")
    }

    // Тест 23. Неопределённый курс
    @Test
    fun nanCurrencyRate() {
        assertInvalidRate("USD,nan")
        assertInvalidRate("USD,NaN")
    }

    // Тест 24. Бесконечное значение курса
    @Test
    fun infiniteCurrencyRate() {
        assertInvalidRate("USD,Infinity")
    }

    // Тест 25. Пустой код валюты
    @Test
    fun emptyCurrencyCode() {
        assertInvalidRate(",96.00")
    }

        // Последние три теста
    // Тест 26. Формирование корректного отчёта
    @Test
    fun writeValidReport() {
        val report = PortfolioReport(
            method = AccountingMethod.FIFO,
            closedDeals = listOf(
                ClosedDeal(
                    "2026-03-20",
                    "USD",
                    1200.0,
                    113800.0,
                    109082.0,
                    4718.0
                )
            ),
            balances = listOf(
                CurrencyBalance(
                    "USD",
                    300.0,
                    92.16,
                    28800.0,
                    1152.0
                )
            ),
            totalRealizedPnlRub = 4718.0,
            taxableBaseRub = 4718.0,
            totalFeesRub = 430.0
        )

        val file = testDirectory
            .resolve("report.txt").toFile()

        manager.writeReport(file.absolutePath, report)

        assertTrue(file.exists())

        val content = file.readText(Charsets.UTF_8)

        assertTrue(content.contains("Метод учёта: FIFO"))
        assertTrue(content.contains("PnL: 4718.00 RUB"))
        assertTrue(
            content.contains("Суммарные комиссии: 430.00")
        )
        assertTrue(content.contains("USD: 300.00"))
        assertTrue(content.contains("оценка: 28800.00"))
        assertTrue(content.contains("переоценка: 1152.00"))
    }

    // Тест 27. Формирование пустого отчёта
    @Test
    fun writeEmptyReport() {
        val report = PortfolioReport(
            method = AccountingMethod.LIFO,
            closedDeals = emptyList(),
            balances = emptyList(),
            totalRealizedPnlRub = 0.0,
            taxableBaseRub = 0.0,
            totalFeesRub = 0.0
        )

        val file = testDirectory
            .resolve("empty_report.txt").toFile()

        manager.writeReport(file.absolutePath, report)

        assertTrue(file.exists())

        val content = file.readText(Charsets.UTF_8)

        assertTrue(content.contains("Метод учёта: LIFO"))

        assertTrue(
            content.contains(
                "Реализованный финансовый результат: 0.00"
            )
        )

        assertTrue(
            content.contains("Суммарные комиссии: 0.00")
        )

        assertTrue(
            content.contains("--- Текущие остатки ---")
        )
    }

    // Тест 28. Ошибка при записи отчёта
    @Test
    fun reportWriteError() {
        val report = PortfolioReport(
            method = AccountingMethod.FIFO,
            closedDeals = emptyList(),
            balances = emptyList(),
            totalRealizedPnlRub = 0.0,
            taxableBaseRub = 0.0,
            totalFeesRub = 0.0
        )

        val file = testDirectory
            .resolve("nonexistent")
            .resolve("report.txt").toFile()

        assertThrows(IOException::class.java) {
            manager.writeReport(file.absolutePath, report)
        }

        assertFalse(file.exists())
    }
}