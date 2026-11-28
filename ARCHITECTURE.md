# Ballistic Framework — архитектура

В v0.1.0 выпущены четыре метода поиска корня, модуль эллиптического уравнения Кеплера и команда `kepler`. Этап 0.2-A добавляет геометрию орбиты, гибкий ввод и команду `orbit-geometry`. Этап 0.2-B добавляет C++ API преобразования аномалий и времени. На этапе 0.2-C появилась команда `orbit-motion` для расчёта радиуса и скорости в плоскости орбиты. Этап 0.2-D добавляет интерактивное меню, экспорт и команду `anomaly`. Оставшаяся работа по v0.2.0 описана в [дорожной карте](ROADMAP.md).

## 1. Цели и границы

Ballistic Framework — библиотека научных вычислений и консольное приложение для гражданской орбитальной механики. Цель v0.2.0 — геометрия, преобразование аномалий и расчёт движения в плоскости орбиты для круговых и эллиптических орбит в двухтельной модели. Релиз включает интерактивные сценарии, экспорт и совместимые команды CLI. Опциональный Python-интерфейс запланирован на v0.3.

## 2. Решения

| Область | Решение |
|---|---|
| Язык | C++20 |
| Сборка | CMake, целевая конфигурация, статические библиотеки |
| Стиль | Google C++ Style, `.h`/`.cc`, clang-format; исключения для контрактов — осознанное отступление |
| Линейная алгебра | Собственные предметные типы; Eigen подключать только при необходимости |
| Зависимости | В v0.2 только стандартная библиотека и CMake, тесты через CTest |
| API | Английские имена, комментарии и справочник. Теория на русском |
| Числа | `double`, единицы СИ и радианы внутри ядра |
| Документация | Markdown, затем Doxygen + MathJax; GitHub Pages позднее |
| Ошибки | Статусы решателей и построителей, исключения на границах контрактов |
| Версии | Семантическое версионирование (0.x — нестабильный API). v0.2.0 сохраняет действующие команды и C++ API v0.1.0 |
| Лицензия | MIT на этапе 0.2-E с copyright, согласованным с владельцем |

## 3. Границы модулей

Стрелка `A -> B` означает, что A зависит от B, а не наоборот.

```mermaid
graph TD
  CLI[ballistic_cli] --> APP[Application / use cases]
  APP --> ASTRO[ballistic_astrodynamics]
  APP --> RES[ballistic_research]
  APP --> NUM[ballistic_numerics]
  RES --> NUM
  RES --> ASTRO
  ASTRO --> NUM
  ASTRO --> COMMON[ballistic_common]
  NUM --> COMMON
```

- `common`: действительно общие типы и константы. Может быть CMake `INTERFACE` target, пока нет исходников.
- `numerics`: универсальные алгоритмы, не зависящие от орбитальной механики, исследовательского модуля и I/O.
- `astrodynamics`: модели двухтельного движения, элементы, конверсии, уравнение Кеплера.
- `research`: конфигурация и выполнение экспериментов, анализ и экспорт. Допускается использовать ядро; ядро не использует research.
- `application`: сценарии использования; сначала достаточно функций CLI, отдельная библиотека только при наличии повторного использования.
- `cli`: разбор ввода и вывод результата. Позднее GUI и bindings используют те же публичные интерфейсы.

Каждый реализованный модуль — отдельная CMake-цель, например `ballistic_numerics`, `ballistic_astrodynamics`; публичные include paths через `target_include_directories`. Потребители подключаются через `target_link_libraries`. Заголовки — C++ API. Не путать статическую компоновку с сетевым API. Не обещаем стабильный бинарный ABI в 0.x.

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

Пример проектных типов, namespace `ballistic::numerics::root_finding`:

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

`RootResult`: status, optional root (последнее конечное приближение, если есть), optional absolute residual, `SolverStatistics`, optional history (можно пустой vector при отключении записи). Наличие root не означает сходимость. `SolverStatistics`: iterations, function_evaluations, first_derivative_evaluations, second_derivative_evaluations, iteration_function_evaluations. `RootIteration`: номер, x, абсолютная невязка, optional step, optional bracket; начальное приближение имеет номер 0. Счётчики измеряют фактические вызовы callback, включая начальные и диагностические вычисления. История не должна инициировать дополнительные вычисления функции: использовать уже вычисленные значения. Не включать пользовательский ввод, I/O или таймер в решатель.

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

Конкретные `final` классы наследуют `RootSolver`; конфигурация семейства через enum (`BracketingMethod::kBisection`, `kGoldenSection`, `NewtonMethod::kNewton`). `FixedPointSolver` на первом этапе один вариант. Виртуальный вызов на решение, а не на каждую итерацию. Ожидаемые типы: `IntervalGuess` для bracketing; `PointGuess` для Newton и fixed point. Проверять функции, необходимые конкретному методу; основной `function` обязателен для единой невязки. Пустая/неподходящая постановка — `kInvalidInput`. Требования к критериям остановки — в MATHEMATICS.md. Шаблонные вычислительные kernels возможны после профилирования.

### 4.3. Будущие интеграторы

`OdeIntegrator` — отдельный контракт для задачи Коши, со своими options/result/history. `RungeKuttaIntegrator` использует общую схему явных RK и `ButcherTableau` (A, b, c, optional embedded weights, порядки формул). Схемы Euler, midpoint, Heun, RK4, Dormand–Prince 5(4). Адаптивный шаг — самостоятельный механизм, неявные RK — отдельное семейство. Не реализовывать этот раздел в v0.1. Выбрать векторный интерфейс при подключении Eigen, а не заранее.

## 5. Орбитальная модель

### 5.1. Сущности

| Тип | Ответственность |
|---|---|
| `CelestialBody` | Имя, положительный гравитационный параметр mu, опциональный опорный радиус для высот |
| `OrbitGeometry` | Валидные a,e; производные p,b,rp,ra по запросу |
| `OrbitOrientation` | Три угла в радианах относительно плоскости и направления, заданных вызывающим кодом |
| `Orbit` | Геометрия, центральное тело, необязательная ориентация. Период, среднее движение, удельные момент и энергия, высоты при известном радиусе |
| `OrbitInput` / `OrbitBuilder` | Неполные или избыточные входные параметры; проверка достаточности и совместимости |
| `KeplerEquation` | f(E), f'(E), phi(E), гарантированный интервал |
| `KeplerSolver` | Связь с RootSolver, формирование нужных начальных условий |
| `AnomalyConverter` | M, E, nu и время относительно известной фазы |
| `OrbitMotion` | Радиус, радиальная и трансверсальная скорости и модуль скорости в заданный момент |
| `KeplerianElements` | Полный набор элементов с эпохой и контекстом представления |
| `CartesianState` | Положение, скорость, эпоха, идентификатор системы отсчёта |
| `StateConverter` | Прямое/обратное преобразование элементов и декартова состояния |
| `Satellite` | Имя, центральное тело, единственное исходное состояние; не наследуется от Orbit |
| `KeplerPropagator` | Независимый расчёт состояния в запрошенную эпоху по начальному состоянию |

В 0.1-D `ballistic_cli` вызывает `KeplerSolver`, а `ballistic_astrodynamics`
зависит от `ballistic_numerics`. `KeplerEquation::Create` проверяет $e$
и $M$ в радианах. `KeplerSolver::Solve` передаёт выбранному численному
методу функции и начальные условия, затем возвращает его `RootResult`.
См. [публичный API](include/ballistic/astrodynamics/kepler/kepler_solver.h) и
[математические соглашения](docs/mathematics/astrodynamics/kepler_equation.md).

### 5.2. Гибкий ввод без потери инвариантов

`OrbitGeometry` хранит $a,e$ и вычисляет остальные характеристики по запросу. Фабрики поддерживают восемь пар из математической спецификации. `OrbitInput` использует `std::optional<double>` для отсутствующих данных. Значение $e=0$ задаёт круговую орбиту. Ориентация опциональна, фаза задаётся отдельно.

`OrbitBuilder` проверяет входные значения, выбирает первую доступную независимую пару в документированном порядке, строит орбиту и проверяет согласованность остальных величин. Отсутствие данных, неподдерживаемая комбинация, недопустимое значение, противоречие и выход за численный диапазон имеют отдельные статусы. Выбор тела по умолчанию принадлежит CLI. Библиотека принимает `CelestialBody` явно. См. [контракт](include/ballistic/astrodynamics/elements/orbit_builder.h) и [вывод формул](docs/mathematics/astrodynamics/orbit_geometry.md).

В 0.2-B `AnomalyConverter` преобразует $M,E,\nu$ и время от опорной фазы.
Угловой результат содержит фазу одного оборота, временные преобразования
работают с полным $M$. Для $M\to E$ и $M\to\nu$ адаптер вызывает существующий
`KeplerSolver`, возвращает его диагностику и выдаёт угол при сходимости.
См. [публичный API](include/ballistic/astrodynamics/conversions/anomaly_converter.h)
и [вывод формул](docs/mathematics/astrodynamics/anomaly_conversions.md).

### 5.3. Источник истины и координаты

На этапе 0.2-C `OrbitMotion::AtTime` принимает готовую `Orbit`, интервал от опорного момента, среднюю аномалию в этот момент и настройки решателя. `AnomalyConverter` вычисляет фазу. При сходимости `OrbitMotion` возвращает четыре скалярные величины в СИ, а диагностика решателя доступна через `kepler_result`. Команда `orbit-motion` отвечает за ввод параметров и вывод результата. [Контракт](include/ballistic/astrodynamics/motion/orbit_motion.h) и [формулы](docs/mathematics/astrodynamics/orbit_motion.md).

Будущий `StateConverter` будет преобразовывать `KeplerianElements` и `CartesianState` в обе стороны. Для него предстоит согласовать внешнюю систему отсчёта, вращение осей, эпоху, шкалу времени и соглашения для круговых и экваториальных орбит. Для тестов обратимости используют физические векторы положения и скорости.

### 5.4. Консольный интерфейс и экспорт

Для операции «истинная аномалия → время прохождения» меню и команда anomaly вызывают AnomalyConverter::PassageTimeFromTrue. Библиотека принимает полный угол в радианах, среднее движение и время опорного перицентра. CLI также принимает период в секундах и переводит его в среднее движение. Результат passage_time_s выражен в секундах на той же шкале, что и время перицентра.

Запуск без аргументов открывает меню. Диалог собирает параметры, переводит выбранные единицы в СИ и вызывает тот же обработчик команды, что и неинтерактивный режим. Обработчик передаёт результат в `CommandResult` с именованными полями и необязательной таблицей итераций. Обе формы ввода используют общий форматтер и сохранение. Математические библиотеки работают независимо от потоков и файлов. [Меню](apps/cli/menu.cc), [контракт результата](apps/cli/command.h), [вывод и сохранение](apps/cli/report.cc).

Форматы TXT, CSV, TSV и DAT используют явные единицы. CSV разделяется запятыми, TSV табуляцией, DAT пробелами. Для машинных форматов используются десятичная точка и `max_digits10`. Данные результата и история итераций образуют отдельные таблицы. Правила представления статуса и отсутствующих значений документируются вместе с форматом. В меню перезапись файла требует подтверждения.

## 6. Исследования и тесты

История — данные решателя, эксперименты — отдельный слой. `ExperimentRunner` запускает методы с подходящими начальными условиями; `ConvergenceAnalyzer` сравнивает невязку, ошибку (если есть независимый эталон), число вызовов и долю успешных решений. `CsvExporter` сохраняет историю и сводку; JSON позже. Бенчмарки: Release, несколько повторов, отключённая история, одинаковые правила точности, отдельно измерять время и количество вычислений. Не выдавать невязку за ошибку. Графики первоначально строить из CSV внешним Python-скриптом (Matplotlib опционален). Не требовать Python для сборки C++ ядра.

Тесты CTest проверяют аналитику, инварианты, ошибки, согласованность конверсий, крайние случаи. В Release проверки должны оставаться активными. GoogleTest/Google Benchmark — только при обоснованном расширении и согласовании. CI на GitHub позднее запускает сборку и тесты.

## 7. Целевая структура (создавать по мере реализации)

```text
ballistic-framework/
  AGENTS.md
  ARCHITECTURE.md
  MATHEMATICS.md
  ROADMAP.md
  README.md
  CMakeLists.txt
  .clang-format
  .gitignore
  include/ballistic/
    common/
    numerics/root_finding/
    numerics/ode/                 # позднее
    astrodynamics/kepler/
    astrodynamics/elements/
    astrodynamics/conversions/
    astrodynamics/motion/
    research/                    # позднее
  src/                          # зеркально публичным модулям
  apps/cli/
  tests/numerics/
  tests/astrodynamics/
  benchmarks/
  examples/
  scripts/visualization/
  docs/mathematics/root_finding/
  docs/mathematics/astrodynamics/
  .github/workflows/             # позднее
```

Не создавать пустые каталоги и заголовки для всех будущих алгоритмов. Для v0.1 достаточно файлов, реально используемых сборкой и документацией.

## 8. Открытые решения

До реализации декартовых преобразований нужно согласовать оси, эпоху и пороги вырожденности. На 0.2-E владелец подтверждает copyright для MIT, проверяет изменения и публикует релиз. Интеграции и внешние зависимости согласуются при появлении конкретной задачи.
