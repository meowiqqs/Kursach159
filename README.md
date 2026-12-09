# Курсовой проект №159
## Система оценки эффективности программ социальной поддержки

[Открыть код расчёта варианта №159](src/modules/individual/variant_mine.hpp)

Учебное веб-приложение на C++17, cpp-httplib и SQLite. Введите пять показателей, чтобы получить индекс эффективности, расходы на получателя, целевой охват, уровень социального эффекта и рекомендацию. Результаты сохраняются в личной истории.

## Сборка и запуск

Нужны компилятор C++17, CMake 3.14+ и SQLite. На Linux установите пакет разработки SQLite, на macOS используется библиотека из SDK. На Windows нужны SQLite DLL и C++17-компилятор.

    cmake -S . -B build
    cmake --build build --config Release
    ctest --test-dir build -C Release --output-on-failure
    ./build/rest_server

Запускайте из корня проекта. На Windows используйте соответствующий путь к сборке, например build\Release\rest_server.exe. Откройте http://127.0.0.1:8080. Другой порт можно передать первым аргументом. Учебные логины user1, admin1 и owner1 используют пароль, совпадающий с логином. Сервер слушает адрес 127.0.0.1, учебная база создаётся в data/rest.db.

Сборка без CMake на macOS:

    mkdir -p build
    c++ -std=c++17 -pthread main.cpp -lsqlite3 -o build/rest_server
    c++ -std=c++17 -Isrc/modules/individual tests/test_main.cpp -o build/variant_tests
    c++ -std=c++17 -pthread tests/http_test.cpp -o build/http_tests
    ./build/variant_tests

## API

Основной интерфейс находится на /, техническая консоль на /api.html:

| Метод и путь | Назначение |
|---|---|
| POST /api/v1.1/auth/login | Получить Bearer-токен |
| POST /api/v1.1/works/calc-individual | Рассчитать показатели и сохранить результат |
| GET /api/v1.1/works/history-individual?limit=10 | Получить собственные расчёты |
| GET /api/v1.1/admin/run-tests-individual | Выполнить модульные тесты, требуется роль admin или owner |

Пример тела расчёта:

    {"budget":20000000,"beneficiaries":8000,"goal_achievement":0.5,"admin_share":0.4,"satisfaction":0.6}

Ответ состоит из пяти строк. В приведённом случае индекс равен 0,59, стоимость равна 2500 руб., охват равен 50%, эффект средний, рекомендация — пересмотреть критерии отбора.

## Методика и проверка

[Описание расчёта](src/modules/individual/README.md) · [Проверка](docs/verification.md)
