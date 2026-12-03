# Конвертер валют и учёт мультивалютных операций (FIFO/LIFO)

Консольное приложение и расчётное ядро для партионного учёта валютных транзакций (`BUY` / `SELL`), расчёта реализованного финансового результата (PnL), налоговой базы и нереализованной переоценки портфеля по методам **FIFO** (*First-In, First-Out*) и **LIFO** (*Last-In, First-Out*).

Проект реализован на **C++17** и **Kotlin (JVM)** с применением архитектурного паттерна **BCE (Boundary–Control–Entity)**. Для обеих реализаций разработано 84 автоматизированных теста. Известные расхождения и ограничения приведены в [отчёте о тестировании](BUG_REPORT.md).

## Содержание

- [Возможности системы](#возможности-системы)
- [Архитектура и структура репозитория](#архитектура-и-структура-репозитория)
- [Требования и установка инструментов](#требования-и-установка-инструментов)
- [Получение проекта](#получение-проекта)
- [Формат входных данных](#формат-входных-данных)
- [Сборка и запуск C++](#сборка-и-запуск-c)
- [Сборка и запуск Kotlin](#сборка-и-запуск-kotlin)
- [Сравнение реализаций](#сравнение-реализаций)
- [Тестирование C++](#тестирование-c)
- [Тестирование Kotlin](#тестирование-kotlin)
- [Сохранение результатов тестирования](#сохранение-результатов-тестирования)
- [Итоги тестирования](#итоги-тестирования)
- [Работа с Git](#работа-с-git)

## Возможности системы

- **Партионный учёт FIFO и LIFO:** списание открытых валютных лотов в порядке приобретения или в обратном порядке, включая частичное закрытие партий и списание из нескольких лотов.
- **Учёт комиссий:** включение комиссии покупки в себестоимость партии и вычет комиссии продажи из выручки.
- **Финансовый результат:** расчёт реализованного PnL и налоговой базы. Текущая реализация суммирует положительные результаты закрытых сделок; заявленное сальдирование прибыли и убытков не реализовано в проверенной версии (BUG-010).
- **Переоценка остатков:** расчёт средневзвешенной цены приобретения, рыночной стоимости и нереализованного PnL.
- **Обработка входных данных:** проверка календарных дат, числовых полей, кодов валют и достаточности остатка; устойчивая сортировка транзакций по дате. Известные ограничения валидации и расхождение с первоначальным ожиданием по хронологии описаны в BUG_REPORT.md.

## Архитектура и структура репозитория

Логика вычислений изолирована от файлового и консольного ввода-вывода:

- **Entity** (`models.hpp` / `Models.kt`): `Transaction`, `Lot`, `ClosedDeal`, `CurrencyBalance`, `PortfolioReport`, перечисления `OperationType` и `AccountingMethod`.
- **Control** (`PortfolioCalculator`): расчётное ядро с двусторонними очередями (`std::deque` / `ArrayDeque`). Доступ к крайним элементам и их удаление выполняются за O(1); обработка продажи дополнительно включает проверку доступного остатка и обход затрагиваемых лотов.
- **Boundary** (`FileManager`, консольный интерфейс `ConsoleController`): чтение CSV с разделителями `,` и `;`, проверка данных, запуск расчётов и экспорт отчёта.

```text
currency-fifo-lifo/
├── cpp/
│   ├── include/
│   │   ├── models.hpp
│   │   ├── portfolio_calculator.hpp
│   │   └── file_manager.hpp
│   ├── src/
│   │   ├── main.cpp
│   │   ├── portfolio_calculator.cpp
│   │   └── file_manager.cpp
│   └── tests/
│       ├── portfolio_calculator_test.cpp
│       └── file_manager_test.cpp
├── kotlin/
│   ├── src/
│   │   ├── main/kotlin/currency/
│   │   │   ├── Models.kt
│   │   │   ├── PortfolioCalculator.kt
│   │   │   ├── FileManager.kt
│   │   │   └── Main.kt
│   │   └── test/kotlin/currency/
│   │       ├── PortfolioCalculatorTest.kt
│   │       └── FileManagerTest.kt
│   ├── gradle/wrapper/
│   │   ├── gradle-wrapper.jar
│   │   └── gradle-wrapper.properties
│   ├── gradlew
│   ├── gradlew.bat
│   ├── build.gradle.kts
│   └── settings.gradle.kts
├── data/
│   ├── transactions.csv
│   └── rates.csv
├── .gitignore
├── CMakeLists.txt
├── BUG_REPORT.md
└── README.md
```

Папки `build/`, `kotlin/build/`, `.gradle/`, `.kotlin/` и `testing_results/` создаются локально и не публикуются в репозитории. Настройки VS Code также локальные.

## Требования и установка инструментов

| Инструмент | Требование / версия конфигурации |
|---|---|
| Компилятор C++ | Поддержка C++17 (Clang++ или GCC) |
| CMake | Рекомендуется 3.24+; в CMakeLists.txt объявлена 3.20 |
| Google Test | 1.15.2 |
| JDK | 25 |
| Kotlin Gradle Plugin | 2.5.0 |
| Gradle Wrapper | 9.8.0 |
| JUnit Jupiter | 5.11.4 |
| JUnit Platform Launcher | 1.11.4 |
| Git | Для получения проекта и совместной разработки |

Тестирование проводилось на macOS (Apple Silicon, ARM64). Для первичной загрузки зависимостей CMake и Gradle необходим доступ к сети. Инструкции ниже рассчитаны прежде всего на macOS и POSIX-совместимый терминал.

На macOS при наличии Homebrew:

```bash
xcode-select --install
brew install cmake kotlin gradle
```

Если JDK 25 ещё не установлен, установите его отдельно, например:

```bash
brew install openjdk@25
```

Убедитесь, что JDK 25 доступен Java и Gradle; при необходимости настройте `JAVA_HOME` и `PATH` по инструкциям установщика. На Apple Silicon с Homebrew можно использовать:

```bash
export JAVA_HOME="$(brew --prefix openjdk@25)/libexec/openjdk.jdk/Contents/Home"
export PATH="$JAVA_HOME/bin:$PATH"
```

Проверка инструментов:

```bash
clang++ --version
cmake --version
java -version
kotlinc -version
git --version
brew --version
gradle --version
```

Глобальная установка Gradle необязательна для обычной сборки: в проекте сохранён Gradle Wrapper. Отдельный `kotlinc` нужен только для ручной сборки JAR.

## Получение проекта

```bash
git clone https://github.com/Maxim-Poletaev/currency-fifo-lifo.git
cd currency-fifo-lifo
git fetch origin
git branch -a
```

После интеграции тестов в `develop`:

```bash
git switch develop
git pull --ff-only origin develop
```

Если тесты ещё находятся в опубликованной ветке `feature/testing`, а не в `develop`, переключитесь на неё:

```bash
git switch feature/testing
```

Все последующие команды сборки и запуска выполняются **из корня репозитория**, если явно не указано иное.

## Формат входных данных

`data/transactions.csv` — журнал валютных операций. Пример контрольного сценария:

```csv
date,type,currency,amount,rate,fee
2026-01-10,BUY,USD,1000.00,90.50,150.00
2026-02-15,BUY,USD,500.00,92.00,80.00
2026-03-20,SELL,USD,1200.00,95.00,200.00
```

Дата задаётся в формате `YYYY-MM-DD`; тип операции — `BUY` или `SELL`; `amount` — количество валюты, `rate` — курс к RUB, `fee` — комиссия в RUB. Допустимы разделители запятая и точка с запятой.

`data/rates.csv` — справочник текущих курсов. Пример:

```csv
currency,rate
USD,96.00
```

Программа принимает четыре позиционных аргумента: путь к транзакциям, путь к курсам, путь к выходному отчёту и метод учёта (`FIFO` или `LIFO`).

## Сборка и запуск C++

### Ручная сборка Clang++

```bash
clang++ -std=c++17 -Wall -Wextra -Icpp/include cpp/src/*.cpp -o converter
```

### Сборка CMake

```bash
cmake -S . -B build
cmake --build build
```

CMake собирает основное приложение `build/converter` и тестовый исполняемый файл `build/currency_tests`, а также формирует `build/compile_commands.json` для инструментов анализа кода.

### Запуск FIFO и LIFO

После ручной сборки:

```bash
./converter data/transactions.csv data/rates.csv report_fifo.txt FIFO
./converter data/transactions.csv data/rates.csv report_lifo.txt LIFO
```

После сборки CMake:

```bash
./build/converter data/transactions.csv data/rates.csv report_fifo.txt FIFO
./build/converter data/transactions.csv data/rates.csv report_lifo.txt LIFO
```

## Сборка и запуск Kotlin

### Ручная сборка JAR

```bash
kotlinc kotlin/src/main/kotlin/currency/*.kt -include-runtime -d converter-kt.jar
```

```bash
java -jar converter-kt.jar data/transactions.csv data/rates.csv report_kt_fifo.txt FIFO
java -jar converter-kt.jar data/transactions.csv data/rates.csv report_kt_lifo.txt LIFO
```

### Сборка Gradle Wrapper

```bash
./kotlin/gradlew -p kotlin --version
./kotlin/gradlew -p kotlin assemble
```

Задача `assemble` собирает приложение без запуска тестов. Полная команда `build` включает тесты и в текущей версии ожидаемо завершается ошибкой из-за известных дефектов:

```bash
./kotlin/gradlew -p kotlin build
```

Для запуска через Gradle задача `run` выполняется с рабочим каталогом проекта Kotlin, поэтому пути к данным задаются относительно `kotlin/`:

```bash
./kotlin/gradlew -p kotlin run --args='../data/transactions.csv ../data/rates.csv ../report_kt_fifo.txt FIFO'
./kotlin/gradlew -p kotlin run --args='../data/transactions.csv ../data/rates.csv ../report_kt_lifo.txt LIFO'
```

На Windows вместо `./kotlin/gradlew` используется `kotlin\gradlew.bat` (пути и команды оболочки при необходимости адаптируются).

## Сравнение реализаций

После формирования отчётов обеими программами:

```bash
diff -u report_fifo.txt report_kt_fifo.txt
diff -u report_lifo.txt report_kt_lifo.txt
```

Отсутствие вывода `diff` означает совпадение сравниваемых файлов. Совпадение на одном наборе входных данных не доказывает полной эквивалентности реализаций.

Для приведённого выше контрольного сценария:

| Показатель | FIFO | LIFO |
|---|---:|---:|
| Себестоимость проданных лотов, RUB | 109082,00 | 109535,00 |
| Реализованный PnL, RUB | 4718,00 | 4265,00 |
| Остаток, USD | 300,00 | 300,00 |
| Средняя цена остатка, RUB | 92,16 | 90,65 |
| Текущая стоимость, RUB | 28800,00 | 28800,00 |
| Нереализованный PnL, RUB | 1152,00 | 1605,00 |
| Сумма комиссий, RUB | 430,00 | 430,00 |

## Тестирование C++

Используется Google Test 1.15.2, подключаемый через CMake FetchContent. Разработано 42 теста: 14 для `PortfolioCalculatorTest` и 28 для `FileManagerTest`.

### Сборка и запуск всех тестов

```bash
cmake -S . -B build
cmake --build build
./build/currency_tests
```

Альтернативный запуск через CTest:

```bash
ctest --test-dir build --output-on-failure
```

### Дополнительные команды

```bash
# Список тестов
./build/currency_tests --gtest_list_tests
ctest --test-dir build -N

# Один тест
./build/currency_tests --gtest_filter=PortfolioCalculatorTest.FifoCalculation

# Группа тестов
./build/currency_tests --gtest_filter='FileManagerTest.*'

# Повторение набора 5 раз
./build/currency_tests --gtest_repeat=5

# Повтор только ранее проваленных тестов CTest
ctest --test-dir build --rerun-failed --output-on-failure

# XML-отчёт Google Test
./build/currency_tests --gtest_output=xml:build/cpp_test_results.xml
```

Для `--rerun-failed` предварительно выполните полный запуск именно через CTest. После редактирования C++-тестов повторно выполните `cmake --build build`.

## Тестирование Kotlin

Используется JUnit 5.11.4 и Gradle. Разработано 42 теста: 14 для `PortfolioCalculatorTest` и 28 для `FileManagerTest`.

```bash
# Все тесты
./kotlin/gradlew -p kotlin test

# Принудительный повтор задач
./kotlin/gradlew -p kotlin test --rerun-tasks --console=plain

# Один тест
./kotlin/gradlew -p kotlin test --tests 'currency.PortfolioCalculatorTest.fifoCalculation'

# Группа тестов
./kotlin/gradlew -p kotlin test --tests 'currency.FileManagerTest'

# Очистка результатов сборки
./kotlin/gradlew -p kotlin clean

# Список задач Gradle
./kotlin/gradlew -p kotlin tasks

# Остановка фоновых процессов Gradle
./kotlin/gradlew -p kotlin --stop
```

HTML-отчёт: `kotlin/build/reports/tests/test/index.html`.
XML-отчёты: `kotlin/build/test-results/test/`.

Открытие HTML-отчёта на macOS:

```bash
open kotlin/build/reports/tests/test/index.html
```

## Сохранение результатов тестирования

Для каждого запуска рекомендуется выбирать отдельное имя каталога. Следующие команды рассчитаны на новый каталог `testing_results/final` (при повторном запуске используйте другое имя, чтобы не смешивать отчёты).

```bash
mkdir -p testing_results/final/cpp testing_results/final/kotlin
cmake --build build
```

В оболочке zsh или Bash включите передачу ненулевого кода завершения через конвейер:

```bash
set -o pipefail
```

```bash
./build/currency_tests --gtest_output=xml:testing_results/final/cpp/results.xml 2>&1 | tee testing_results/final/cpp/console.txt
```

```bash
./kotlin/gradlew -p kotlin test --rerun-tasks --console=plain 2>&1 | tee testing_results/final/kotlin/console.txt
```

В текущем состоянии оба запуска содержат известные проваленные тесты, поэтому ненулевой код завершения ожидаем. После завершения Gradle сохраните отчёты (при наличии сформированных файлов):

```bash
cp -R kotlin/build/reports/tests/test testing_results/final/kotlin/html
cp -R kotlin/build/test-results/test testing_results/final/kotlin/xml
open testing_results/final/kotlin/html/index.html
find testing_results/final -type f
```

Локальные журналы и автоматически сформированные отчёты исключены из Git через `.gitignore`. Сводные результаты и способы воспроизведения дефектов публикуются в `BUG_REPORT.md`.

## Итоги тестирования

### Динамика

| Этап | Всего | PASS | FAIL | Успешность |
|---|---:|---:|---:|---:|
| Первоначальное тестирование | 82 | 70 | 12 | 85,37% |
| Повторное и регрессионное тестирование | 82 | 73 | 9 | 89,02% |
| Финальное тестирование | 84 | 75 | 9 | 89,29% |

На финальном этапе адаптированы две проверки текста исключений и добавлены два теста сальдирования. Наборы первого и финального запусков не полностью идентичны.

### Финальный запуск

| Реализация | Всего | PASS | FAIL | Успешность |
|---|---:|---:|---:|---:|
| C++ | 42 | 37 | 5 | 88,10% |
| Kotlin | 42 | 38 | 4 | 90,48% |
| **Итого** | **84** | **75** | **9** | **89,29%** |

Зарегистрировано 11 дефектов и замечаний: 5 исправлены, 5 остаются открытыми (включая уточнение модели налоговой базы), 1 изменение поведения требует согласования. Доля успешных тестов не является метрикой покрытия исходного кода.

Известные ограничения:

- C++ допускает NaN в отдельных числовых полях; обе реализации допускают бесконечный валютный курс.
- Правила округления половинных значений в C++ и Kotlin различаются.
- Суммирование только прибыльных сделок не соответствует заявленному сальдированию; правило налоговой базы требует согласования.
- Автоматическая сортировка транзакций расходится с первоначальным ожиданием теста об отклонении нарушенной хронологии.

Проваленные тесты намеренно сохранены для воспроизведения дефектов. Полное соответствие требованиям не подтверждено. Подробности: [BUG_REPORT.md](BUG_REPORT.md).

## Работа с Git

### Организация веток

- `main` — основная ветка проекта.
- `develop` — интеграционная ветка.
- `feature/cpp-core` — разработка ядра C++.
- `feature/kotlin-port` — реализация Kotlin.
- `fix/validation-and-tax-netting` — работа над исправлениями.
- `feature/testing` — тесты, инфраструктура и документация тестирования.

### Основные команды

```bash
git status
git branch -a
git branch --show-current
git fetch origin
git --no-pager log --all --oneline --graph --decorate -20
git diff
git diff --stat
git ls-files --others --exclude-standard
```

Просмотр конкретного коммита и проверка различий:

```bash
git --no-pager show --stat 9c3f6cf
git --no-pager show 9c3f6cf
git --no-pager diff 9c3f6cf HEAD -- cpp/src kotlin/src/main
```

### Создание новой ветки и коммитов

Пример для новой задачи (не выполняйте повторно создание уже существующей ветки `feature/testing`):

```bash
git switch develop
git pull --ff-only origin develop
git switch -c feature/example
```

Проверка локальных настроек автора коммитов:

```bash
git config user.name
git config user.email
```

Добавление конкретных файлов, просмотр индекса и коммит (пример):

```bash
git add README.md
git diff --cached --stat
git diff --cached --check
git commit -m "docs: обновлена документация проекта"
```

Публикация текущей ветки тестирования:

```bash
git push -u origin feature/testing
```

После публикации Pull Request создаётся на GitHub из `feature/testing` в `develop`. В описании необходимо указать результаты тестирования, известные дефекты и факт наличия девяти проваленных тестов. Слияние выполняется после проверки изменений участниками проекта; обязательные проверки CI, если настроены, могут препятствовать слиянию.

### Дополнительно: локальная среда разработки

При наличии установленной команды VS Code:

```bash
code -n .
```

Для IntelliSense расширения C/C++ можно использовать `build/compile_commands.json`, созданный CMake. Локальные настройки `.vscode/` не включаются в репозиторий.
