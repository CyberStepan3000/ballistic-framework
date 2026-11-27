# Ballistic Framework

Учебная библиотека на C++20 для численных методов и гражданской орбитальной
механики. Библиотека ищет корень скалярной функции по интервалу или по
начальному приближению четырьмя методами. Консольное приложение выводит версию проекта.

## Сборка и запуск

Команды проверены из корня проекта в PowerShell на Windows с GCC 15.2.0
(MSYS2 MinGW-w64), CMake и CTest 4.1.1, Ninja 1.13.1.

```powershell
cmake -S . -B build-debug -G Ninja -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build-debug
ctest --test-dir build-debug --output-on-failure
.\build-debug\ballistic_cli.exe

cmake -S . -B build-release -G Ninja -DCMAKE_CXX_COMPILER=g++ -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
ctest --test-dir build-release --output-on-failure
.\build-release\ballistic_cli.exe
```

В обеих конфигурациях CLI выводит `Ballistic Framework 0.1.0-dev`.
При конфигурации Debug CMake создаёт `build-debug/compile_commands.json`.
Расширение C/C++ в VS Code берёт из него стандарт языка, пути заголовков
и определения макросов для каждого исходного файла.
CTest проверяет параметры решателя, четыре численных метода и вывод CLI.

## Интервальные методы этапа 0.1-B

Передайте в `BracketingSolver::Solve` функцию, начальный интервал и допуски.
Для проверки сходимости используйте `status`, поскольку конечное приближение
возможно и при исчерпании лимита. Библиотека возвращает статистику вызовов. Историю
сужений можно включить через `record_history`.

Вывод формул, примеры вызова и результаты на известных корнях приведены
на страницах [бисекции](docs/mathematics/root_finding/bisection.md)
и [золотого сечения](docs/mathematics/root_finding/golden_section.md).

## Методы с начальным приближением этапа 0.1-C

Передайте `PointGuess{x0}` и исходную функцию. Методу последовательных
приближений дополнительно требуется отображение `iteration_function`,
методу Ньютона — `first_derivative`. В истории видны фактическое изменение
аргумента и невязка в новой точке. Примеры кода и разбор сходимости приведены
на страницах [последовательных приближений](docs/mathematics/root_finding/fixed_point.md)
и [метода Ньютона](docs/mathematics/root_finding/newton.md).

## Файлы этапа 0.1-A

```text
.
├── .clang-format                                      формат Google, 80 столбцов
├── .gitignore                                         исключения для каталогов сборки
├── CMakeLists.txt                                     цели, версия и регистрация тестов
├── README.md                                          сборка и запуск
├── apps/cli/main.cc                                   точка входа CLI
├── include/ballistic/numerics/root_finding/root_options.h  публичный контракт
├── src/numerics/root_finding/root_options.cc           проверка параметров
└── tests/numerics/root_options_test.cc                 тест контракта
```

Параметры собраны в структуре `RootOptions`. Функция `IsValidRootOptions`
принимает конечные, строго положительные допуски по аргументу и невязке
и положительный лимит итераций. Запись истории по умолчанию выключена.
CLI и тест линкуются с одной статической библиотекой `ballistic_numerics`.

Границы модулей описаны в [архитектуре](ARCHITECTURE.md), соглашения о
допусках — в [математической спецификации](MATHEMATICS.md).
Порядок работы и критерии готовности заданы в [AGENTS.md](AGENTS.md)
и [плане разработки](ROADMAP.md).
