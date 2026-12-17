[![C++ Build and Tests](https://github.com/akhmedov123/rest-s/actions/workflows/ci.yml/badge.svg?branch=%D0%BA%D0%BE%D0%B4)](https://github.com/akhmedov123/rest-s/actions)

# Калькулятор стоимости привлечения клиента (CAC)

Курсовая работа по программированию на C++17. Ахмедов Б. А., УИБО-04-25.

Модуль вычисляет среднюю стоимость привлечения одного нового клиента за выбранный период. Консольный калькулятор и REST-сервер вызывают одну реализацию.

**CAC = (расходы на маркетинг + расходы на продажи) / число новых клиентов.**

---

## Индивидуальный модуль `variant_mine`

Калькулятор стоимости привлечения клиента реализован в [src/modules/individual/variant_mine.hpp](src/modules/individual/variant_mine.hpp). Его подключает к REST-серверу [task.hpp](src/modules/individual/task.hpp).

Автоматизированные тесты находятся в [tests/test_variant_mine.cpp](tests/test_variant_mine.cpp).

Набор включает **48 тестов (Т01–Т48)**. Первые 24 проверяют расчёт, округление до копейки и граничные значения. Остальные 24 проверяют отказ при некорректных данных, включая нулевое число клиентов, отрицательные расходы и пропущенные поля.

### Сборка и запуск тестов на Windows

Для сборки используются CMake и компилятор MSVC. Откройте PowerShell в корне проекта и выполните команды по очереди. Если сервер уже запущен, остановите его перед проверкой HTTP, чтобы освободить порт 8080.

```powershell
cmake -S . -B build
cmake --build build --config Debug --verbose
ctest --test-dir build -C Debug --output-on-failure
```

**Ожидаемый результат** — все группы CTest проходят успешно (`100% tests passed`). При наличии Python 3 к модульным тестам добавляются проверки консоли и REST API.

Чтобы увидеть результат каждого из 48 тестов отдельно, выполните команду для сборки Visual Studio.

```powershell
.\build\Debug\test_variant_mine.exe
```

Последняя строка успешного запуска — `48/48`.

---

## Проверка за минуту

Скачайте ветку **код** и откройте терминал в корне проекта. Для консольной версии достаточно компилятора C++17.

~~~sh
g++ -std=c++17 console/cac.cpp -o cac
~~~

В Windows запустите `./cac.exe`, в Linux или macOS — `./cac`. Введите три числа по одному на строке.

~~~text
45000
15000
120
~~~

Ожидаемый итог — 60 000 рублей расходов и 500 рублей за одного клиента. Расходы вводятся в рублях от 0 до 1 000 000 000 000, с точкой и максимум двумя знаками после неё. Количество клиентов — целое от 1 до 1 000 000 000. Суммы хранятся в копейках. Половина копейки округляется вверх. При ошибке ввода программа выдаёт сообщение и завершается с кодом 1.

## Сборка через CMake

Понадобятся CMake 3.20+, компилятор C++17 и Python 3.9+ для дополнительных тестов. В Windows подойдёт Visual Studio 2022 с компонентом «Разработка классических приложений на C++». Для сервера в Linux требуется пакет libsqlite3-dev. В Windows загрузчик сначала использует системную winsqlite3.dll, при её отсутствии ищет sqlite3.dll рядом с программой и в системном каталоге.

~~~sh
git clone -b код https://github.com/akhmedov123/rest-s.git
cd rest-s
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
~~~

Для сборки без сервера и SQLite добавьте `-DBUILD_SERVER=OFF` к команде конфигурации. Перед HTTP-тестом освободите порт 8080. Тест использует временную базу данных и сам завершает сервер.

| Программа | Windows, генератор Visual Studio | Linux, Makefiles |
|---|---|---|
| Консоль | `./build/Debug/cac.exe` | `./build/cac` |
| Сервер | `./build/Debug/rest_server.exe` | `./build/rest_server` |
| Тесты C++ | `./build/Debug/test_variant_mine.exe` | `./build/test_variant_mine` |

## Демонстрация REST API

Запустите сервер из корня репозитория с каталогом data. Проверьте [GET /health](http://localhost:8080/health). Откройте frontend/index.html, выполните вход под учебной учётной записью user1 / user1, выберите «Расчёт по своему варианту» и отправьте запрос. Используйте локальную учебную среду с тестовыми данными.

POST /api/v1.1/works/calc-individual

~~~json
{"marketing_spend":45000,"sales_cost":15000,"new_customers":120}
~~~

Успешный ответ HTTP 200

~~~json
{"total_cost":60000.00,"cac":500.00}
~~~

Сервер отклоняет ошибочные данные с HTTP 400. Отсутствие действующей сессии даёт HTTP 401. История доступна по GET /api/v1.1/works/history-individual.

## Архитектура

| Путь | Назначение |
|---|---|
| [main.cpp](main.cpp) | Запуск сервера и регистрация маршрутов |
| [src/modules/individual/variant_mine.hpp](src/modules/individual/variant_mine.hpp) | Input, Output, parse, validate, calculate, to_json |
| [src/modules/individual/task.hpp](src/modules/individual/task.hpp) | Обработка HTTP и сохранение истории |
| [src/database.hpp](src/database.hpp) | SQLite |
| [console/cac.cpp](console/cac.cpp) | Консольная программа |
| [tests/test_variant_mine.cpp](tests/test_variant_mine.cpp) | 48 проверок ядра |
| [tests/console_check.py](tests/console_check.py) | 12 проверок консольного ввода |
| [tests/cac.py](tests/cac.py) | 27 запросов калькулятора, роли, история и встроенные тесты |
| [CMakeLists.txt](CMakeLists.txt) | Сборка и регистрация тестов CTest |
| [.github/workflows/ci.yml](.github/workflows/ci.yml) | Проверки на Windows и Linux |

[Методические указания](src/modules/individual/README.md) · [Описание варианта](CAC.md) · [Исходное руководство сервера](SERVER.md)
