# Assignment III · Звіт про розслідування

## Середовище

- Компілятор і версія: g++ 15.2.0
- Налагоджувач gdb
- Команди збірки й перевірки

c++ -std=c++17 -g -O0 -Wall -Wextra -pedantic main.cpp job.cpp planner.cpp report.cpp diagnostics.cpp -o print_queue
./print_queue busy
c++ -std=c++17 -g -O0 -Wall -Wextra -pedantic tests.cpp job.cpp planner.cpp report.cpp diagnostics.cpp -o tests
./tests
## Дефекти

| № | Сценарій або назва тесту | Очікувано | Фактично до | Першопричина і виправлення | Результат після |
| --- | --- | --- | --- | --- | --- |
| 1 | test_cost_overflow | cost_micros=3'000'000'000 | -1294967296 
 | int overflow на ціні у рядку report.cpp:23. перед множенням треба дописати int64_t| 3'000'000'000 |
| 2 | test_urgent_job | 32 scheduled 31 defered | 32 defered 31 scheduled| planner.cpp:25 неправильна обробка urgent, треба знак > а не < | 32 scheduled 31 defered |
| 3 | test_max_copyes | 41 scheduled | 41 invalid | порівнює з < 50 строго, а треба не строго(<=) у 5 рядку job.cpp | 41 scheduled |
| 4 | test_duplex| 20 pages total | 15 pages | у job.cpp:10 неправильне округлення duplex. треба job.duplex ? (job.pages + 1) / 2 : job.pages і потім множити на copies | 20 pages |

## Спостереження в налагоджувачі

- Вхідні дані й місце, де став помітним симптом
    у рядку 5 у job.cpp бачимо що valid_copies=false, а має бути true.
- Точка зупинки та перехід між модулями
    зупинка на valid_jobs(), job={.id=41,.pages=2,.copies=50,.priority=Priority::normal}
- Перше неправильне значення або рішення, очікуване і фактичне
    valid_copies=false, має бути true. 

## Цільовий лог

- Один запис і гіпотеза, яку він перевіряє
DEBUG event=invalid_job job_id=103 job.pages=0; job.copies=1
перевіряє чи дійсно правильно ми відкинули певний event.
- Назви тестів для `debug`, `info` і `off`
test_debug_of_invalid()
test_info_of_invalid()
test_debug_off()
test_bad_job_and_exact_budget()

## Перевірка UBSan

- Команда запуску
clang++ -std=c++17 -g -O1 -fsanitize=undefined -fno-sanitize-recover=undefined main.cpp job.cpp planner.cpp report.cpp diagnostics.cpp -o print_queue_ubsan
./print_queue_ubsan bulk
- Повідомлення або місце зупинки в налагоджувачі, рядок і значення до виправлення
report.cpp:23:46: runtime error: signed integer overflow: 3200 * 1000000 cannot be represented in type 'int'
SUMMARY: UndefinedBehaviorSanitizer: undefined-behavior report.cpp:23:46
- Результат повторного запуску після виправлення
Job 301 | sheets=3200 | cost_micros=3200000000
Job 302 | sheets=4 | cost_micros=4000000
Deferred:
Invalid:
Total sheets: 3204
Remaining sheets: 796
Total cost (micro-UAH): 3204000000

## Фінальна перевірка

- Команда, результат повного запуску тестів і код завершення

./tests
All checks passed
код завершення 0
