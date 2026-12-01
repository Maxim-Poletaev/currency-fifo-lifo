package currency

import java.io.File
import java.io.FileNotFoundException
import java.util.Locale

class FileManager {

    private fun splitCsv(line: String): List<String> {
        val delim = if (line.contains(';')) ';' else ','
        return line.trimEnd('\r').split(delim)
    }

    private fun parseAndValidateLine(
        line: String,
        lineNumber: Int,
        prevDate: String?
    ): Transaction {
        val cols = splitCsv(line)
        require(cols.size == 6) { "Ошибка формата в строке $lineNumber" }

        val date = cols[0]
        require(date.length == 10 && date[4] == '-' && date[7] == '-') {
            "Некорректная дата в строке $lineNumber"
        }
        if (prevDate != null && date < prevDate) {
            throw IllegalArgumentException("Нарушена хронология в строке $lineNumber")
        }

        val opType = when (cols[1]) {
            "BUY" -> OperationType.BUY
            "SELL" -> OperationType.SELL
            else -> throw IllegalArgumentException("Неизвестный тип операции в строке $lineNumber")
        }

        val currency = cols[2]
        val amount = cols[3].toDoubleOrNull()
            ?: throw IllegalArgumentException("Некорректное количество в строке $lineNumber")
        val rate = cols[4].toDoubleOrNull()
            ?: throw IllegalArgumentException("Некорректный курс в строке $lineNumber")
        val fee = cols[5].toDoubleOrNull()
            ?: throw IllegalArgumentException("Некорректная комиссия в строке $lineNumber")

        require(currency.isNotEmpty() && amount > 0.0 && rate > 0.0 && fee >= 0.0) {
            "Некорректные числовые поля в строке $lineNumber"
        }

        return Transaction(date, opType, currency, amount, rate, fee)
    }

    fun readTransactions(filePath: String): List<Transaction> {
        val file = File(filePath)
        if (!file.exists() || !file.canRead()) {
            throw FileNotFoundException("FileNotFoundError: не удалось открыть $filePath")
        }

        val result = mutableListOf<Transaction>()
        var prevDate: String? = null

        file.readLines(Charsets.UTF_8).forEachIndexed { index, rawLine ->
            val lineNum = index + 1
            if (lineNum == 1 || rawLine.isBlank()) return@forEachIndexed
            val tx = parseAndValidateLine(rawLine, lineNum, prevDate)
            prevDate = tx.date
            result.add(tx)
        }
        return result
    }

    fun readCurrentRates(filePath: String): Map<String, Double> {
        val file = File(filePath)
        if (!file.exists() || !file.canRead()) {
            throw FileNotFoundException("FileNotFoundError: не удалось открыть $filePath")
        }

        val rates = mutableMapOf<String, Double>()
        file.readLines(Charsets.UTF_8).forEachIndexed { index, rawLine ->
            val lineNum = index + 1
            if (lineNum == 1 || rawLine.isBlank()) return@forEachIndexed
            val cols = splitCsv(rawLine)
            val rate = cols.getOrNull(1)?.toDoubleOrNull()
            require(cols.size == 2 && rate != null && rate > 0.0) {
                "Ошибка в файле курсов, строка $lineNum"
            }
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
        sb.appendLine("Налогооблагаемая база: ${f(report.taxableBaseRub)} RUB")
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