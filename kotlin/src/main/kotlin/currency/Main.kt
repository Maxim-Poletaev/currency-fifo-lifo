package currency

import kotlin.system.exitProcess

class ConsoleController {
    fun execute(
        txPath: String,
        ratesPath: String,
        outPath: String,
        method: AccountingMethod
    ): Int {
        return try {
            val fm = FileManager()
            val transactions = fm.readTransactions(txPath)
            val rates = fm.readCurrentRates(ratesPath)

            val calculator = PortfolioCalculator(method)
            calculator.processTransactions(transactions)
            val report = calculator.buildReport(rates)

            fm.writeReport(outPath, report)
            println("Отчёт успешно сформирован: $outPath")
            0
        } catch (ex: Exception) {
            System.err.println("Ошибка выполнения: ${ex.message}")
            1
        }
    }
}

fun main(args: Array<String>) {
    val txPath = args.getOrElse(0) { "data/transactions.csv" }
    val ratesPath = args.getOrElse(1) { "data/rates.csv" }
    val outPath = args.getOrElse(2) { "report_kt.txt" }
    val method = if (args.getOrNull(3) == "LIFO") AccountingMethod.LIFO else AccountingMethod.FIFO

    val code = ConsoleController().execute(txPath, ratesPath, outPath, method)
    if (code != 0) exitProcess(code)
}