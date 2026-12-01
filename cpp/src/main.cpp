#include "file_manager.hpp"
#include "portfolio_calculator.hpp"
#include <iostream>

class ConsoleController {
public:
    int execute(const std::string& txPath, const std::string& ratesPath,
                const std::string& outPath, AccountingMethod method) {
        try {
            FileManager fm;
            auto transactions = fm.readTransactions(txPath);
            auto rates = fm.readCurrentRates(ratesPath);

            PortfolioCalculator calculator(method);
            calculator.processTransactions(transactions);
            auto report = calculator.buildReport(rates);

            fm.writeReport(outPath, report);
            std::cout << "Отчёт успешно сформирован: " << outPath << "\n";
            return 0;
        } catch (const std::exception& ex) {
            std::cerr << "Ошибка выполнения: " << ex.what() << "\n";
            return 1;
        }
    }
};

int main(int argc, char* argv[]) {
    std::string txPath = (argc > 1) ? argv[1] : "data/transactions.csv";
    std::string ratesPath = (argc > 2) ? argv[2] : "data/rates.csv";
    std::string outPath = (argc > 3) ? argv[3] : "report.txt";
    AccountingMethod method = (argc > 4 && std::string(argv[4]) == "LIFO")
                                  ? AccountingMethod::LIFO
                                  : AccountingMethod::FIFO;

    ConsoleController controller;
    return controller.execute(txPath, ratesPath, outPath, method);
}