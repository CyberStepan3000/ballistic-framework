# Ballistic Framework

Учебная библиотека на C++20 для численных методов и гражданской орбитальной
механики. Команда `kepler` решает эллиптическое уравнение Кеплера
четырьмя численными методами. Команда `orbit-geometry` вычисляет геометрию
орбиты, а `orbit-motion` — радиус и скорость в заданный момент.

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

В обеих конфигурациях CLI выводит `Ballistic Framework 0.1.0`.
При конфигурации Debug CMake создаёт `build-debug/compile_commands.json`.
Расширение C/C++ в VS Code берёт из него стандарт языка, пути заголовков
и определения макросов для каждого исходного файла.
CTest проверяет численные методы, уравнение Кеплера, геометрию орбиты,
преобразования аномалий и работу команд CLI.

## Преобразование аномалий

В C++ API `AnomalyConverter` преобразует среднюю, эксцентрическую и
истинную аномалии в радианах. По среднему движению и опорной фазе он
также связывает полный угол со временем. Вызов из CLI запланирован
на 0.2-D. См. [формулы и пример C++](docs/mathematics/astrodynamics/anomaly_conversions.md).

## Геометрия орбиты

~~~powershell
.\build-release\ballistic_cli.exe orbit-geometry --help
.\build-release\ballistic_cli.exe orbit-geometry --a-m 7000000 --e 0
~~~

Можно указать одну из восьми независимых пар. Например, `--rp-m` и
`--ra-m` задают апсиды, а `--period-s` и `--e` задают период и
эксцентриситет. Лишние поля проверяются на согласованность. Все длины
задаются в метрах, период — в секундах. `--mu-m3-s2` задаёт другое
центральное тело. Для него высоты доступны при явном `--radius-m`.
По умолчанию используется Земля. `--radius-m` также позволяет изменить
её опорный радиус. См. [формулы и примеры](docs/mathematics/astrodynamics/orbit_geometry.md).

## Радиус и скорость в заданный момент

~~~powershell
.\build-release\ballistic_cli.exe orbit-motion --a-m 10 --e 0.6 --mu-m3-s2 40 --elapsed-s 4.853981633974483
~~~

На этом учебном эллипсе через 4,854 с после перицентра получается
радиус 10 м. Радиальная скорость равна +1,2 м/с (спутник удаляется),
трансверсальная — 1,6 м/с, полная — 2 м/с с округлением.
Время `--elapsed-s` можно задать со знаком минус. Если отсчёт начинается
в другой точке, задайте среднюю аномалию этой точки через `--M0-rad`.
По умолчанию она равна нулю, а гравитационный параметр соответствует Земле.
Все параметры перечислены в `orbit-motion --help`.
[Вывод формул и круговой случай](docs/mathematics/astrodynamics/orbit_motion.md).

## Уравнение Кеплера

Для строки $t=500$ с на слайде 12 используйте табличные $e=0.75$ и
$M=0.8928$ рад.

~~~powershell
.\build-release\ballistic_cli.exe kepler --e 0.75 --M-rad 0.8928 --method newton --history
~~~

CLI выводит `status=converged` и `E_rad=1.6409549213641932`.
В строке `abs_residual_rad` показано значение $|E-e\sin E-M|$.
`--history` добавляет таблицу приближений, шагов и границ интервала
там, где они доступны. Для сравнения замените `newton` на `bisection`,
`golden-section` или `fixed-point`.

Эксцентриситет задаётся в $[0,1)$, средняя аномалия — в $[0,2\pi]$ рад.
Допуски `--x-tol` и `--f-tol` по умолчанию равны $10^{-10}$ рад.
При исчерпании `--max-iterations` (по умолчанию 1000) CLI показывает
статус и последнее приближение, если оно есть. Код завершения `0`
означает успех, `1` — результат расчёта без сходимости, `2` — ошибка
аргументов или выполнения команды. Числа вводятся с десятичной точкой.

Все команды и параметры показывает `ballistic_cli --help`. Вывод формул,
результаты четырёх методов и ограничения описаны в
[документации по уравнению Кеплера](docs/mathematics/astrodynamics/kepler_equation.md).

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
CLI использует `ballistic_astrodynamics`, которая линкуется с
`ballistic_numerics`. Тесты численных методов используют `ballistic_numerics`
напрямую.

Границы модулей описаны в [архитектуре](ARCHITECTURE.md), соглашения о
допусках — в [математической спецификации](MATHEMATICS.md).
Порядок работы и критерии готовности заданы в [AGENTS.md](AGENTS.md)
и [плане разработки](ROADMAP.md).
