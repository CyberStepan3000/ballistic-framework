# Ballistic Framework

Учебная библиотека на C++20 для численных методов и орбитальной
механики. Команда `kepler` решает эллиптическое уравнение Кеплера
четырьмя численными методами. Команда `orbit-geometry` вычисляет геометрию
орбиты, а `orbit-motion` — радиус и скорость в заданный момент.

[HTML-справочник v0.2.1 на GitHub Pages](https://cyberstepan3000.github.io/ballistic-framework/docs/)
содержит описание алгоритмов, иллюстрации и примеры C++ и CLI.
[Локальную копию](docs/index.html) можно открыть в браузере.

---
Если вам как-то пригодилось это приложение при обучении, поставьте звезду, мне будет приятно
---

## Сборка и запуск

### Что требуется для сборки

- Компилятор C++20 и стандартная библиотека с поддержкой `std::format`, `std::filesystem` и числовых `std::from_chars` / `std::to_chars`.
- CMake 3.20 или новее. CTest поставляется с CMake.
- Генератор сборки и соответствующий инструмент — Ninja, Make или MSBuild.
- Git для клонирования репозитория. Исходники также доступны в архиве релиза.

Для GCC используйте версию 13 или новее с соответствующей libstdc++. Для Clang проверьте версию подключённой стандартной библиотеки. Поддержка формата описана в документации [GCC](https://gcc.gnu.org/gcc-13/changes.html#libstdcxx) и [libc++](https://libcxx.llvm.org/Status/Cxx20.html).

### Linux

Установите инструменты средствами своего дистрибутива. Например, в Ubuntu 24.04 доступны следующие пакеты.

~~~sh
sudo apt update
sudo apt install g++-13 cmake ninja-build git
git clone https://github.com/CyberStepan3000/ballistic-framework.git
cd ballistic-framework
cmake -S . -B build-release -G Ninja -DCMAKE_CXX_COMPILER=g++-13 -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
ctest --test-dir build-release --output-on-failure
./build-release/ballistic_cli
~~~

### macOS

Нужны Xcode Command Line Tools с современным Apple Clang и libc++ с поддержкой указанных возможностей C++20. CMake и Ninja можно установить через Homebrew.

~~~sh
xcode-select --install
brew install cmake ninja
git clone https://github.com/CyberStepan3000/ballistic-framework.git
cd ballistic-framework
cmake -S . -B build-release -G Ninja -DCMAKE_CXX_COMPILER=clang++ -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
ctest --test-dir build-release --output-on-failure
./build-release/ballistic_cli
~~~

### Windows

Для MinGW-w64 нужны GCC 13+, CMake, Ninja и Git, доступные в PATH. Команды PowerShell ниже проверены с MSYS2 MinGW-w64. При сборке через Visual Studio установите workload «Desktop development with C++», Windows SDK и CMake. Используйте Developer PowerShell для Visual Studio.

~~~powershell
git clone https://github.com/CyberStepan3000/ballistic-framework.git
cd ballistic-framework
cmake -S . -B build-msvc -G "Visual Studio 17 2022" -A x64
cmake --build build-msvc --config Release
ctest --test-dir build-msvc -C Release --output-on-failure
.\build-msvc\Release\ballistic_cli.exe
~~~

Проверки проекта выполнены на Windows с GCC 15.2.0. Инструкции Linux, macOS и MSVC требуют проверки на соответствующей системе. Для Debug задайте отдельный каталог и `-DCMAKE_BUILD_TYPE=Debug` с Ninja/Make или `--config Debug` и `-C Debug` с Visual Studio.

### Скачать готовую программу для Windows

В [релизе v0.2.0](https://github.com/CyberStepan3000/ballistic-framework/releases/tag/v0.2.0) доступен [ballistic_cli-v0.2.0-windows-x64.exe](https://github.com/CyberStepan3000/ballistic-framework/releases/download/v0.2.0/ballistic_cli-v0.2.0-windows-x64.exe). Сохраните его в удобный каталог и запустите из PowerShell.

~~~powershell
.\ballistic_cli-v0.2.0-windows-x64.exe
.\ballistic_cli-v0.2.0-windows-x64.exe --version
~~~

Этот EXE собран для Windows x64 со статически подключёнными библиотеками GCC и C++. Для запуска достаточно Windows с её системными библиотеками.

### Проверенные команды MinGW-w64

Изменения версий описаны в [заметках к выпуску](CHANGELOG.md). Лицензия проекта — [MIT](LICENSE).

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

Без аргументов CLI выводит название, версию из CMake и меню. Для проверки версии в скрипте используйте `--version`.
При конфигурации Debug CMake создаёт `build-debug/compile_commands.json`.
Расширение C/C++ в VS Code берёт из него стандарт языка, пути заголовков
и определения макросов для каждого исходного файла.
CTest проверяет численные методы, уравнение Кеплера, геометрию орбиты,
преобразования аномалий и работу команд CLI.

## Интерактивное меню

Из корня проекта запустите `.\build-release\ballistic_cli.exe` в PowerShell.
Выберите номер и нажмите Enter.

| Пункт | Операция |
|---|---|
| 1 | Решение уравнения Кеплера. Можно выбрать метод, допуски и запись истории итераций. |
| 2 | Геометрия орбиты по одной из восьми пар параметров. |
| 3 | Преобразование аномалий, переход между временем и средней аномалией, время прохождения точки по истинной аномалии. |
| 4 | Радиус, радиальная и трансверсальная скорости и модуль скорости на заданный момент. |
| 5 / 0 | Справка / выход. |

Например, выберите **4**, единицу длины `km`, введите большую полуось
`7000`, эксцентриситет `0` и время `500` с. Нажмите Enter для остальных
полей. Это круговая орбита Земли с радиусом 7 000 000 м и нулевой
радиальной скоростью. Выбранная единица показана рядом с каждым вводимым
углом и расстоянием. Результаты выводятся в СИ. В числовых полях меню
допускаются и `0,99`, и `0.99`. В аргументах команд используйте точку.
При запросе GM клавиша Enter выбирает значение Земли, показанное в подсказке.
В пункте геометрии также виден опорный радиус Земли в выбранной единице.
Если ввести собственный GM, радиус для расчёта высот можно указать отдельно.
Пустая строка принимает предложенное значение, `:back` отменяет текущий
ввод. После расчёта `s` сохраняет результат, `m` открывает меню, `q`
завершает программу. Если записана история, `h` сохраняет её отдельно.
При сохранении выберите формат и введите путь без кавычек, в том числе
если в нём есть пробелы. Для замены существующего файла подтвердите `y`.

## Экспорт из командной строки

~~~powershell
.\build-release\ballistic_cli.exe orbit-motion --a-m 7000000 --e 0 --elapsed-s 500 --format csv --output "orbit result.csv"
.\build-release\ballistic_cli.exe kepler --e 0.75 --M-rad 0.8928 --method newton --history --format tsv --output "iterations.tsv"
~~~

Все четыре команды принимают `--format txt|csv|tsv|dat` и `--output PATH`.
По умолчанию формат TXT и результат отправляется в stdout. При указании
пути команда заменяет файл после подготовки отчёта. Сообщения об ошибках и
предупреждения направляются в stderr.

TXT использует подписанные поля. CSV, TSV и DAT содержат заголовок и
строки значений, разделённых соответственно запятой, табуляцией или пробелом.
Имена размерных столбцов указывают единицы. Дробный разделитель — точка,
точность записи — `max_digits10`. Успешный расчёт имеет статус `success`,
для решателя Кеплера — `converged`. У Кеплера статус несходимости сопровождается
кодом завершения 1, а приближение и невязка выводятся при их наличии.

У команды `kepler --history` обычный вывод включает сводку и итерации.
С явным `--format` или `--output` эта команда экспортирует таблицу итераций.
Для отдельной сводки вызовите её без `--history`. Недоступные поля сводки
пропускаются. В истории отсутствующие шаг или границы интервала обозначаются
пустыми ячейками в CSV/TSV и знаком `-` в TXT/DAT.

## Преобразование аномалий

Чтобы узнать, когда спутник пройдёт заданную точку, выберите в меню **3 → true → time**. Введите истинную аномалию, эксцентриситет, затем период в секундах или среднее движение в рад/с. Последнее поле — время прохождения опорного перицентра в секундах. Enter задаёт ноль. Например, при периоде 6000 с и времени перицентра 10 с углу 180° соответствует 3010 с, а углу 540° — 9010 с.

~~~powershell
.\build-release\ballistic_cli.exe anomaly --from true --to time --value 3.141592653589793 --e 0.6 --period-s 6000 --tau-s 10
~~~

В команде угол задаётся в радианах. Выходное поле passage_time_s содержит время на шкале опорного перицентра. Вместо --period-s можно указать --n-rad-s из расчёта геометрии орбиты.

В C++ API `AnomalyConverter` преобразует среднюю, эксцентрическую и
истинную аномалии в радианах. По среднему движению и опорной фазе он
также связывает полный угол со временем. Например, команда ниже вычисляет
среднюю аномалию через 500 с при заданных начальной фазе и среднем движении.

~~~powershell
.\build-release\ballistic_cli.exe anomaly --from time --to mean --value 500 --n-rad-s 0.001 --M0-rad 0.2
~~~

Результат равен 0,7 рад с округлением. Названия углов в команде — `mean`,
`eccentric`, `true`. Для пары углов укажите `--e`, входной угол и результат
измеряются в радианах. См. [формулы и пример C++](docs/index.html#notes-anomalies).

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
её опорный радиус. См. [формулы и примеры](docs/index.html#notes-geometry).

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
[Вывод формул и круговой случай](docs/index.html#notes-motion).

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

Список команд выводит `ballistic_cli --help`, параметры решателя — `ballistic_cli kepler --help`. Вывод формул,
результаты четырёх методов и ограничения описаны в
[документации по уравнению Кеплера](docs/index.html#notes-kepler).

## Интервальные методы этапа 0.1-B

Передайте в `BracketingSolver::Solve` функцию, начальный интервал и допуски.
Для проверки сходимости используйте `status`, поскольку конечное приближение
возможно и при исчерпании лимита. Библиотека возвращает статистику вызовов. Историю
сужений можно включить через `record_history`.

Вывод формул, примеры вызова и результаты на известных корнях приведены
в разделах [бисекции](docs/index.html#notes-bisection)
и [золотого сечения](docs/index.html#notes-golden-section).

## Методы с начальным приближением этапа 0.1-C

Передайте `PointGuess{x0}` и исходную функцию. Методу последовательных
приближений дополнительно требуется отображение `iteration_function`,
методу Ньютона — `first_derivative`. В истории видны фактическое изменение
аргумента и невязка в новой точке. Примеры кода и разбор сходимости приведены
в разделах [последовательных приближений](docs/index.html#notes-fixed-point)
и [метода Ньютона](docs/index.html#notes-newton).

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
