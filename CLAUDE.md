# CLAUDE.md

exe-cpp-framework: the thin C++ version of exe-unity-framework (https://github.com/jungminna03/exe-unity-framework), made
with R3Cpp (https://github.com/jungminna03/R3Cpp) and Siv3D (OpenSiv3D 0.6.16). Public repository. The fuller version with
resource / sound / UI managers is arimu-cpp-framework (Project Arimu runs on it).

## Rules (owner decision, 2026-12-03)

- **Readability is the main value.** Open one function and see the whole flow (the Rx "start" function): streams and
  the functions registered to them let each feature's cycle be read and judged on its own line.
  - A scene's `OnRunAsync` is its start: on top the cycles that run for the whole scene (one line = `stream.Where(condition)
    .Subscribe(what to do).AddTo(whileRunning)`, a local `R3::DisposableBag`), below the flow (co_await / co_return).
  - Do not move the cycle list into other functions (no `Connect()`). When it grows, group it by feature with a blank line
    and a comment. Logic goes into the features (Model / ViewModel); only the wiring stays in `OnRunAsync`.
  - Conditions go in `Where`, not in an `if` inside the handler. Branch on values (an enum), not on indexes
    (`WhenAny(...).second`, not `.first == 1`). Skip parameters a handler does not use (`[this] { ... }`, `[](auto)`).
  - The README leads with this ("Read one function, see the whole scene") and shows the full ingame `OnRunAsync`.
- **Thin on purpose.** The framework fixes only what repeats between scenes: the flow (MetaGame → `CoreLoop<TResult>::RunAsync`:
  cover → SceneContext → Construct → PrepareAsync → uncover → OnRunAsync → cover), hand-written DI (`AppContext` /
  `SceneContext`, non-copyable, passed by reference), input streams with the two guarantees (ignore the subscribe frame,
  complete as canceled at scene end), the loading screen.
- **Do not add in-scene structure here** (component systems, UI / resource / sound managers, ECS). The inside of a scene
  belongs to each game. A shared in-scene helper is added only after two games show the same pattern.
- **The sample shows the recommended in-scene split:** one feature = Model / ViewModel / View; the core loop keeps only the
  cycle list and the flow, both in `OnRunAsync`. Keep the whole repository readable in one sitting.
- **Async = R3Cpp only.** Keep R3Cpp's interface identical to R3 (see R3Cpp/CLAUDE.md).
- **Checks for every change:** build (Debug, 0 warnings outside Siv3D's ThirdParty), then run the sample with `--autoplay`
  and read `App/R3CppReport.txt` (self-check PASS, no leaks, no errors). Other tests may be skipped.
- Keep README.md / README.ko.md / README.ja.md in sync.

## Style

English comments (public repo), tabs, Allman braces, `m_` members, Siv3D types (`String`, `Array` ...), `R3::` always
qualified. Commit prefixes: `[ADD]`, `[FIX]`, `[REFACTOR]`, `[DOCS]`.
