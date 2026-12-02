package currency

import java.io.File
import java.io.FileNotFoundException
import java.time.LocalDate
import java.time.format.ResolverStyle
import java.time.format.DateTimeFormatter
import java.util.Locale

class FileManager {

    private val strictDateFormatter = DateTimeFormatter.ofPattern("uuuu-MM-dd")
        .withResolverStyle(ResolverStyle.STRICT)

    private fun isValidDate(date: String): Boolean {
        if (date.length != 10) return false
        return try {
            LocalDate.parse(date, strictDateFormatter)
            true
        } catch (_: Exception) {
            false
        }
    }

    private fun splitCsv(line: String): List<String> {
        val delim = if (line.contains(';')) ';' else ','
        return line.trimEnd('\r').split(delim)
    }

    private fun parseStrictDouble(str: String, lineNumber: Int, fieldName: String): Double {
        if (str.isEmpty() || str[0].isWhitespace()) {
            throw IllegalArgumentException("Строка $lineNumber: некорректное число в поле '$fieldName'")
        }
        return str.toDoubleOrNull()
            ?: throw IllegalArgumentException("Строка $lineNumber: некорректное числовое значение '$str' в поле '$fieldName'")
    }

    private fun parseLine(line: String, lineNumber: Int): Transaction {
        val cols = splitCsv(line)
        require(cols.size == 6) { "Строка $lineNumber: ожидалось 6 колонок, получено ${cols.size}" }

        val date = cols[0]
        require(isValidDate(date)) {
            "Строка $lineNumber: некорректная календарная дата '$date'"
        }

        val opType = when (cols[1]) {
            "BUY" -> OperationType.BUY
            "SELL" -> OperationType.SELL
            else -> throw IllegalArgumentException("Строка $lineNumber: неизвестный тип операции '${cols[1]}'")
        }

        val currency = cols[2]
        require(currency.isNotEmpty()) { "Строка $lineNumber: не указан код валюты" }

        val amount = parseStrictDouble(cols[3], lineNumber, "amount")
        val rate = parseStrictDouble(cols[4], lineNumber, "rate")
        val fee = parseStrictDouble(cols[5], lineNumber, "fee")

        require(amount > 0.0 && rate > 0.0 && fee >= 0.0) {
            "Строка $lineNumber: значения amount и rate должны быть > 0, а fee >= 0"
        }

        return Transaction(date, opType, currency, amount, rate, fee)
    }

    fun readTransactions(filePath: String): List<Transaction> {
        val file = File(filePath)
        if (!file.exists() || !file.canRead()) {
            throw FileNotFoundException("FileNotFoundError: не удалось открыть файл $filePath")
        }

        val result = mutableListOf<Transaction>()
        file.readLines(Charsets.UTF_8).forEachIndexed { index, rawLine ->
            val lineNum = index + 1
            if (lineNum == 1 || rawLine.isBlank()) return@forEachIndexed
            result.add(parseLine(rawLine, lineNum))
        }

        return result.sortedBy { it.date }
    }

    fun readCurrentRates(filePath: String): Map<String, Double> {
        val file = File(filePath)
        if (!file.exists() || !file.canRead()) {
            throw FileNotFoundException("FileNotFoundError: не удалось открыть файл $filePath")
        }

        val rates = mutableMapOf<String, Double>()
        file.readLines(Charsets.UTF_8).forEachIndexed { index, rawLine ->
            val lineNum = index + 1
            if (lineNum == 1 || rawLine.isBlank()) return@forEachIndexed
            val cols = splitCsv(rawLine)
            require(cols.size == 2 && cols[0].isNotEmpty()) {
                "Строка $lineNum: неверный формат справочника курсов"
            }
            val rate = parseStrictDouble(cols[1], lineNum, "rate")
            require(rate > 0.0) { "Строка $lineNum: курс валюты должен быть больше 0" }
            rates[cols[0]] = rate
        }
        return rates
    }

    fun writeReport(filePath: String, report: PortfolioReport) {
        val sb = StringBuilder()
        val f = { v: Double -> String.format(Locale.US, "%.2f", v) }

        sb.appendLine("Метод учёта: ${report.method}\n")
        sb.appendLine("--- Закрытые сделки ---")
        for (d in report.closedDeals) {
            sb.appendLine(
                "${d.sellDate} | ${d.currency} | Кол-во: ${f(d.soldAmount)} | " +
                    "Выручка: ${f(d.netProceedsRub)} | Себест.: ${f(d.matchedCostRub)} | " +
                    "PnL: ${f(d.pnlRub)} RUB"
            )
        }

        sb.appendLine("\n--- Итоги за период ---")
        sb.appendLine("Реализованный финансовый результат: ${f(report.totalRealizedPnlRub)} RUB")
        sb.appendLine("Налогооблагаемая база (сальдированная): ${f(report.taxableBaseRub)} RUB")
        sb.appendLine("Суммарные комиссии: ${f(report.totalFeesRub)} RUB\n")

        sb.appendLine("--- Текущие остатки ---")
        for (b in report.balances) {
            sb.appendLine(
                "${b.currency}: ${f(b.totalAmount)} (ср. цена: ${f(b.weightedAvgCostRub)}, " +
                    "оценка: ${f(b.currentValueRub)} RUB, переоценка: ${f(b.unrealizedPnlRub)} RUB)"
            )
        }

        File(filePath).writeText(sb.toString(), Charsets.UTF_8)
    }
}