# Ballistic Framework — архитектура

В ветке `main` доступен [HTML-справочник v0.2.1](docs/index.html). Вычислительная часть v0.2, выпущенная в [v0.2.0](https://github.com/CyberStepan3000/ballistic-framework/releases/tag/v0.2.0), включает четыре метода поиска корня, геометрию орбиты, преобразования аномалий и времени и расчёт движения в плоскости. Все четыре сценария доступны в интерактивном меню и через команды `kepler`, `orbit-geometry`, `anomaly` и `orbit-motion` с экспортом результатов. Следующие этапы описаны в [дорожной карте](ROADMAP.md).

## 1. Цели и границы

Ballistic Framework — библиотека научных вычислений и консольное приложение для гражданской орбитальной механики. Орбитальные расчёты используют невозмущённую двухтельную модель для круговых и эллиптических орбит. Опциональный Python-интерфейс запланирован на v0.3.

## 2. Решения

| Область | Решение |
|---|---|
| Язык | C++20 |
| Сборка | CMake, целевая конфигурация, статические библиотеки |
| Стиль | Google C++ Style, `.h`/`.cc`, clang-format; исключения для контрактов — осознанное отступление |
| Линейная алгебра | Собственные предметные типы; Eigen подключать только при необходимости |
| Зависимости | В v0.2 только стандартная библиотека и CMake, тесты через CTest |
| API | Английские имена и комментарии в заголовках. Теория и руководство на русском |
| Числа | `double`, единицы СИ и радианы внутри ядра |
| Документация | Корневые спецификации и [HTML-справочник на GitHub Pages](https://cyberstepan3000.github.io/ballistic-framework/docs/). Генерация Doxygen/MathJax запланирована |
| Ошибки | Статусы решателей и построителя. Фабрики значений возвращают пустой `std::optional` при недопустимом вводе. CLI перехватывает исключения на внешней границе |
| Версии | Семантическое версионирование (0.x — нестабильный API). v0.2.0 сохраняет действующие команды и C++ API v0.1.0 |
| Лицензия | [MIT License](LICENSE) |

## 3. Границы модулей

Стрелки показывают зависимости целей в [CMakeLists.txt](CMakeLists.txt).

```mermaid
graph TD
  CLI[ballistic_cli] --> ASTRO[ballistic_astrodynamics]
  ASTRO --> NUM[ballistic_numerics]
```

- `numerics` отвечает за универсальные алгоритмы и контракты поиска корней.
- `astrodynamics` реализует двухтельную модель, орбитальные элементы, преобразования аномалий и уравнение Кеплера.
- `cli` выполняет сценарии использования, обрабатывает ввод, форматирует и сохраняет результаты.

Расчётные модули собираются в статические библиотеки. `ballistic_astrodynamics` публично линкуется с `ballistic_numerics`, поэтому соответствующие численные типы доступны и CLI. В 0.x публичный контракт задаётся на уровне исходных заголовков из `include/ballistic`.

Отдельные модули `application`, `research` и `common` возможны при появлении сценариев повторного использования, исследовательских задач и общих типов.

## 4. Численные методы

### 4.1. Классификация по задаче, затем по семейству

| Задача | Семейства (по мере реализации) |
|---|---|
| `root_finding` | `BracketingSolver` (bisection, golden-section bracketing), `FixedPointSolver`, `NewtonFamilySolver`, позднее `SecantFamilySolver`, гибридные методы |
| `ode` | `RungeKuttaIntegrator` (явные RK и вложенные схемы), позднее многошаговые и неявные методы |
| `optimization` | `DerivativeFreeOptimizer`, `FirstOrderOptimizer`, `SecondOrderOptimizer` |
| `quadrature`, `interpolation`, `linear_algebra` | Позднее, по мере возникновения конкретных задач |

Поиск корня золотым сечением из учебной презентации не является золотым сечением для минимизации. Методы первого/второго порядка в оптимизации классифицируются по используемой информации о производных, а не порядку сходимости.

### 4.2. Общий контракт поиска корня (v0.1)

Публичные типы этапа 0.1-B доступны в [root_solver.h](include/ballistic/numerics/root_finding/root_solver.h), интервальные методы — в [bracketing_solver.h](include/ballistic/numerics/root_finding/bracketing_solver.h).

Для старта из одной точки доступны [FixedPointSolver](include/ballistic/numerics/root_finding/fixed_point_solver.h) и [NewtonFamilySolver](include/ballistic/numerics/root_finding/newton_family_solver.h). Оба возвращают исходную невязку и используют единые правила остановки, подсчёта вызовов и записи истории.

Основные типы из пространства имён `ballistic::numerics::root_finding`.

```cpp
using ScalarFunction = std::function<double(double)>;
struct RootProblem {
  ScalarFunction function;
  ScalarFunction first_derivative;
  ScalarFunction second_derivative;
  ScalarFunction iteration_function;
};
struct IntervalGuess { double left; double right; };
struct PointGuess { double x0; };
struct TwoPointGuess { double x0; double x1; };
using RootInitialGuess = std::variant<IntervalGuess, PointGuess, TwoPointGuess>;
struct RootOptions {
  double x_tolerance = 1e-10;
  double f_tolerance = 1e-10;
  std::size_t max_iterations = 1000;
  bool record_history = false;
};
enum class SolverStatus {
  kConverged, kMaxIterations, kInvalidInput, kInvalidBracket,
  kZeroDerivative, kNumericalError, kStagnation
};
```

`RootResult` содержит `status`, необязательные `root` и `absolute_residual`, `statistics` и вектор `history`. При отключённой записи вектор пуст. Готовность решения определяется статусом. `RootIteration` хранит номер, аргумент, абсолютную невязку, необязательный шаг и необязательные границы интервала. Начальная запись имеет номер 0. Счётчики измеряют фактические вызовы функций, включая начальные и завершившиеся численной ошибкой. История переиспользует результаты этих вызовов. Решатели выполняют только вычисления.

```cpp
class RootSolver {
 public:
  virtual ~RootSolver() = default;
  virtual RootResult Solve(const RootProblem& problem,
                           const RootInitialGuess& initial_guess,
                           const RootOptions& options) const = 0;
  virtual std::string_view Name() const = 0;
};
```

Конкретные классы `final` наследуют `RootSolver`. `BracketingSolver` выбирает бисекцию или золотое сечение через `BracketingMethod`. `NewtonFamilySolver` поддерживает классический `NewtonMethod::kNewton`. Один вызов `Solve` выполняет весь поиск. Интервальные методы принимают `IntervalGuess`, точечные — `PointGuess`. Объявленные `TwoPointGuess` и `second_derivative` пока зарезервированы под будущие методы. `function` обязательна для невязки, а дополнительные функции проверяются выбранным решателем. Неподходящий старт, отсутствующая функция или неверные настройки дают `kInvalidInput`. [Критерии остановки](MATHEMATICS.md#3-единый-численный-контракт)

### 4.3. Будущие интеграторы

`OdeIntegrator` — отдельный контракт для задачи Коши, со своими options/result/history. `RungeKuttaIntegrator` использует общую схему явных RK и `ButcherTableau` (A, b, c, optional embedded weights, порядки формул). Схемы Euler, midpoint, Heun, RK4, Dormand–Prince 5(4). Адаптивный шаг — самостоятельный механизм, неявные RK — отдельное семейство. Не реализовывать этот раздел в v0.1. Выбрать векторный интерфейс при подключении Eigen, а не заранее.

## 5. Орбитальная модель

### 5.1. Реализованные сущности

| Тип | Ответственность |
|---|---|
| `CelestialBody` | Имя, положительный гравитационный параметр mu, опциональный опорный радиус для высот |
| `OrbitGeometry` | Валидные a,e; производные p,b,rp,ra по запросу |
| `OrbitOrientation` | Три угла в радианах относительно плоскости и направления, заданных вызывающим кодом |
| `Orbit` | Геометрия, центральное тело, необязательная ориентация. Период, среднее движение, удельные момент и энергия, высоты при известном радиусе |
| `OrbitInput` / `OrbitBuilder` | Неполные или избыточные входные параметры; проверка достаточности и совместимости |
| `KeplerEquation` | f(E), f'(E), phi(E), гарантированный интервал |
| `KeplerSolver` | Связь с RootSolver, формирование нужных начальных условий |
| `AnomalyConverter` | M, E, nu, время от опорной фазы и время прохождения заданной точки |
| `OrbitMotion` | Радиус, радиальная и трансверсальная скорости и модуль скорости в заданный момент |

Команда `kepler` вызывает `KeplerSolver`. `KeplerEquation::Create`
проверяет эксцентриситет $e$ и среднюю аномалию $M$ в радианах.
`KeplerSolver::Solve` передаёт выбранному численному
методу функции и начальные условия, затем возвращает его `RootResult`.
См. [публичный API](include/ballistic/astrodynamics/kepler/kepler_solver.h) и
[математические соглашения](docs/index.html#notes-kepler).

### 5.2. Гибкий ввод без потери инвариантов

`OrbitGeometry` хранит $a,e$ и вычисляет остальные характеристики по запросу. Фабрики поддерживают восемь пар из математической спецификации. `OrbitInput` использует `std::optional<double>` для отсутствующих данных. Значение $e=0$ задаёт круговую орбиту. Ориентация опциональна, фаза задаётся отдельно.

`OrbitBuilder` проверяет входные значения, выбирает первую доступную независимую пару в документированном порядке, строит орбиту и проверяет согласованность остальных величин. Отсутствие данных, неподдерживаемая комбинация, недопустимое значение, противоречие и выход за численный диапазон имеют отдельные статусы. Выбор тела по умолчанию принадлежит CLI. Библиотека принимает `CelestialBody` явно. См. [контракт](include/ballistic/astrodynamics/elements/orbit_builder.h) и [вывод формул](docs/index.html#notes-geometry).

`AnomalyConverter` преобразует $M,E,\nu$ и время от опорной фазы.
Угловой результат содержит фазу одного оборота, временные преобразования
работают с полным $M$. Для $M\to E$ и $M\to\nu$ адаптер вызывает существующий
`KeplerSolver`, возвращает его диагностику и выдаёт угол при сходимости.
См. [публичный API](include/ballistic/astrodynamics/conversions/anomaly_converter.h)
и [вывод формул](docs/index.html#notes-anomalies).

### 5.3. Источник истины и координаты

`OrbitMotion::AtTime` принимает готовую `Orbit`, интервал от опорного момента, среднюю аномалию в этот момент и настройки решателя. `AnomalyConverter` вычисляет фазу. При успешном вычислении движения `sample` содержит радиус, радиальную и трансверсальную составляющие скорости и её модуль в СИ. После попытки решения Кеплера его диагностика доступна через `kepler_result`. Команда `orbit-motion` отвечает за ввод параметров и вывод результата. [Контракт](include/ballistic/astrodynamics/motion/orbit_motion.h) и [формулы](docs/index.html#notes-motion).

Будущий `StateConverter` будет преобразовывать `KeplerianElements` и `CartesianState` в обе стороны. Для него предстоит согласовать внешнюю систему отсчёта, вращение осей, эпоху, шкалу времени и соглашения для круговых и экваториальных орбит. Для тестов обратимости нужно сравнивать физические векторы положения и скорости. `Satellite` и `KeplerPropagator` рассматриваются для дальнейших задач распространения состояния.

### 5.4. Консольный интерфейс и экспорт

Для операции «истинная аномалия → время прохождения» меню и команда anomaly вызывают AnomalyConverter::PassageTimeFromTrue. Библиотека принимает полный угол в радианах, среднее движение и время опорного перицентра. CLI также принимает период в секундах и переводит его в среднее движение. Результат passage_time_s выражен в секундах на той же шкале, что и время перицентра.

Запуск без аргументов открывает меню. Диалог собирает параметры, переводит выбранные единицы в СИ и вызывает тот же обработчик команды, что и неинтерактивный режим. Обработчик передаёт результат в `CommandResult` с именованными полями и необязательной таблицей итераций. Обе формы ввода используют общий форматтер и сохранение. Математические библиотеки работают независимо от потоков и файлов. [Меню](apps/cli/menu.cc), [контракт результата](apps/cli/command.h), [вывод и сохранение](apps/cli/report.cc).

Форматы TXT, CSV, TSV и DAT используют явные единицы. CSV разделяется запятыми, TSV табуляцией, DAT пробелами. Для машинных форматов используются десятичная точка и `max_digits10`. Данные результата и история итераций образуют отдельные таблицы. Правила представления статуса и отсутствующих значений документируются вместе с форматом. В меню перезапись файла требует подтверждения.

## 6. Исследования и тесты

Сейчас доступны опциональная история решателя, счётчики вызовов и экспорт отчётов через CLI. [Пример сравнения четырёх методов](docs/index.html#notes-kepler-воспроизводимый-пример) воспроизводится обычными вызовами `kepler`.

В исследовательском модуле планируются `ExperimentRunner` для запуска экспериментов, `ConvergenceAnalyzer` для сравнения невязки, ошибки по независимому эталону, числа вызовов и доли успешных решений, а также `CsvExporter` для сводок и истории. JSON рассматривается как дополнительный формат. Для бенчмарков предусмотрены Release, несколько повторов, отключённая история, одинаковые правила точности и раздельный учёт времени и количества вычислений. Графики можно строить из CSV внешним скриптом. Сборка C++ ядра остаётся независимой от Python.

При включённом `BUILD_TESTING` [CMakeLists.txt](CMakeLists.txt) регистрирует 14 проверок CTest для численных методов, орбитальной модели и CLI. Проверки активны в Debug и Release. GitHub Pages уже развёртывает статический справочник через встроенный сценарий GitHub Actions. Автоматическая сборка и CTest на GitHub пока запланированы. Подключение GoogleTest или Google Benchmark требует согласования.

## 7. Структура репозитория

```text
ballistic-framework/
  AGENTS.md
  RULES.md
  ARCHITECTURE.md
  MATHEMATICS.md
  ROADMAP.md
  README.md
  CHANGELOG.md
  CMakeLists.txt
  LICENSE
  .clang-format
  .gitignore
  include/ballistic/
    numerics/root_finding/
    astrodynamics/kepler/
    astrodynamics/elements/
    astrodynamics/conversions/
    astrodynamics/motion/
  src/                          # зеркально публичным модулям
  apps/cli/
  tests/numerics/
  tests/astrodynamics/
  tests/cli/
  docs/
    index.html                  # автономный справочник
    .nojekyll
```

[Автономный HTML](docs/index.html) содержит встроенные иллюстрации и сценарии интерфейса. Он открывается из файла или на [GitHub Pages](https://cyberstepan3000.github.io/ballistic-framework/docs/) без сборки.

## 8. Открытые решения

До реализации декартовых преобразований нужно согласовать оси, эпоху и пороги вырожденности. Интеграции и внешние зависимости согласуются при появлении конкретной задачи.
