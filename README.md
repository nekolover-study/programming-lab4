# ЛР4. Многопоточность

## Гонка

Из корня репозитория при установленном .NET SDK 8. Сначала выполняется короткое измерение для четырёх потоков и 256 символов, затем фиксированная серия BenchmarkDotNet.

```bash
dotnet run -c Release --project race -- 4 256
dotnet run -c Release --project race -- bench
```

Вывод гонки показывает первые 40 символов каждой дорожки в порядке финиша. Время стартовых барьеров, генерации и создания потоков включено. В stopwatch.txt и Race-report.html сохранены исходные измерения.

## Вариант 10 и алгоритм банкира

```bash
g++ -std=c++20 -pthread -O2 cpp/main.cpp -o threads
cargo build --release --manifest-path rust/Cargo.toml
./threads cards < cards.txt
rust/target/release/lab4 cards < cards.txt
./threads banker < banker.txt
rust/target/release/lab4 banker < banker.txt
```

cards принимает число записей, число потоков 1–256, вид операции и включённые даты ГГГГ-ММ-ДД. Далее по одной строке на услугу, поля разделены вертикальной чертой. Сумма в копейках, операции deposit, withdrawal, transfer, payment. Карты условные. Время в наносекундах. Сумма должна помещаться в 64-разрядное целое со знаком.

banker принимает число процессов и типов ресурсов, затем Available, строки Allocation, строки Max и один запрос. Первое число запроса — индекс процесса от нуля. Для каждого нового сценария запускайте программу заново. Проверки четырёх исходов сохранены в check.txt.
