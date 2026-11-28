# Ballistic Framework — архитектура

Версия проекта документации 0.3. Реализованы четыре метода поиска корня, модуль эллиптического уравнения Кеплера и команда `kepler` в CLI. Остальные разделы описывают согласованное направление и предлагаемые контракты.

## 1. Цели и границы

Ballistic Framework — персональная библиотека научных вычислений и инженерное приложение для гражданской орбитальной механики. Первая задача: численно решить эллиптическое уравнение Кеплера четырьмя алгоритмами из учебной презентации. Долгосрочные цели: переиспользуемые численные методы, преобразование орбитальных состояний, распространение движения, вычислительные эксперименты, полноценная документация. Первая пользовательская оболочка — C++ CLI. Qt и Python bindings — позднее. Только круговые и эллиптические кеплеровы орбиты на начальном этапе.

## 2. Решения

| Область | Решение |
|---|---|
| Язык | C++20 |
| Сборка | CMake, целевая конфигурация, статические библиотеки |
| Стиль | Google C++ Style, `.h`/`.cc`, clang-format; исключения для контрактов — осознанное отступление |
| Линейная алгебра | Собственные предметные типы; Eigen подключать только при необходимости |
| Зависимости | В v0.1 только стандартная библиотека и CMake; CTest для тестов |
| API | Английские имена, комментарии и справочник; теория на русском |
| Числа | `double`, единицы СИ и радианы внутри ядра |
| Документация | Markdown, затем Doxygen + MathJax; GitHub Pages позднее |
| Ошибки | Статусы решателей и построителей, исключения на границах контрактов |
| Версии | Семантическое версионирование (0.x — нестабильный API) |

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
| `OrbitOrientation` | i, RAAN, аргумент перицентра в известной системе координат; явно согласованные соглашения для сингулярных случаев |
| `Orbit` | Композиция geometry, orientation, central body; период, среднее движение и т. п. |
| `OrbitInput` / `OrbitBuilder` | Неполные или избыточные входные параметры; проверка достаточности и совместимости |
| `KeplerEquation` | f(E), f'(E), phi(E), гарантированный интервал |
| `KeplerSolver` | Связь с RootSolver, формирование нужных начальных условий |
| `AnomalyConverter` | M, E, nu и время относительно известной фазы |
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

Каноническое представление геометрии — a,e. Начать с фабрик `FromSemiMajorAxisAndEccentricity`, `FromSemiLatusRectumAndEccentricity`, `FromApsides`, `FromPeriodAndEccentricity`; расширять по таблице в MATHEMATICS.md. Хранить только независимые параметры; производные вычислять. `OrbitInput` использует `std::optional<double>` для отсутствующих данных. Ноль не означает отсутствие.

`OrbitBuilder` сначала выбирает поддерживаемый независимый набор, строит геометрию, затем проверяет все дополнительные параметры с размерностно корректными абсолютными и относительными допусками. Недостаточные, неподдерживаемые, противоречивые или недопустимые данные имеют разные диагностические статусы. Не обещаем восстановление из произвольных шести величин. Не использовать общий нелинейный решатель до появления реальной потребности.

Фаза задаётся типизированным `std::variant<TrueAnomaly, EccentricAnomaly, MeanAnomaly, TimeSincePeriapsis>` (последний допустим только при известном перицентре или явно определённой опорной фазе). Для круговых/экваториальных орбит добавлять нужные угловые представления вместе с тестами. Абсолютная эпоха сама по себе не задаёт фазу. Начальное состояние включает эпоху отдельно.

### 5.3. Источник истины и координаты

При реализации Satellite в v0.3 предлагается хранить одно каноническое `CartesianState` + центральное тело; фабрики принимают декартово состояние или орбиту и фазу, конвертируя при создании. `Orbit` остаётся самостоятельной геометрической моделью; элементы спутника вычисляются по запросу. Не хранить независимые изменяемые копии орбиты и состояния. Окончательное соглашение о специализированных типах векторов/эпохе уточнить перед v0.3. Для v0.3 ограничиться одной документированной центрально-тельной инерциальной системой; никаких неявных преобразований в TEME/ITRF/J2000 или между шкалами времени. Круговые и экваториальные сингулярности — обязательный предмет тестирования до выпуска v0.3.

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
    astrodynamics/elements/       # позднее
    astrodynamics/conversions/    # позднее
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

Точный выбор компилятора и генератора CMake, лицензия GitHub-репозитория, конкретные версии внешних зависимостей, формат долговременного хранения эпох и координатных кадров, пороги вырожденности и поддержка ретроградных экваториальных случаев. Не выбирать лицензию и не публиковать репозиторий без согласия владельца. Данный документ — проектное решение, а не отчёт о выполненной реализации.
