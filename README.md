# exe-cpp-framework

🌏 **English** · [한국어](README.ko.md) · [日本語](README.ja.md)

The **thin** C++ version of [exe-unity-framework](https://github.com/jungminna03/exe-unity-framework) — a framework for
building small games quickly — with just enough code to see how a game is written on it. Made with two libraries:

- **[R3Cpp](https://github.com/jungminna03/R3Cpp)** — Cysharp/R3 + the UniTask async model in C++ (reactive streams + `co_await`)
- **[Siv3D](https://github.com/Siv3D/OpenSiv3D)** (OpenSiv3D 0.6.16) — the C++ game engine

## Read one function, see the whole scene

Readability is the point. Open a scene's `OnRunAsync` and everything the scene does is there, in two parts:

- **Top: the cycles** that run for the whole scene. One line = one stream and the function registered to it ("when this
  happens, do that"), so each feature's cycle can be read and judged on its own line.
- **Bottom: the flow**, top to bottom. `co_await` input, time and model events; `co_return` where to go next.

```cpp
R3::UniTask<SceneResult> IngameLoop::OnRunAsync(R3::CancellationToken ct)
{
    // ---- Cycles for the whole scene: one line = stream -> what to do ----
    R3::DisposableBag whileRunning;   // released when this function returns
    const auto notAsking = [this](auto) { return !m_popup.IsOpen(); };

    // Counter: Submit -> +1 -> the number pops
    Scene().input.Submit().Where(notAsking).Subscribe([this] { m_counter.Add(); }).AddTo(whileRunning);
    m_counter.Scored().Subscribe([this](int score) { m_counterViewModel.OnScored(score); }).AddTo(whileRunning);
    R3::Observable<>::EveryUpdate().Subscribe([this] { m_counterViewModel.Advance(Scene::DeltaTime()); }).AddTo(whileRunning);

    // ---- Flow: top to bottom ----
    // Play until the goal, or until "Yes" in the pause popup. The first one wins; the other is canceled.
    const auto playing = R3::CancellationTokenSource::CreateLinkedTokenSource({ ct });
    const PlayEnd end = (co_await R3::UniTask<>::WhenAny(std::vector{
        m_counter.Cleared().Select([](auto) { return PlayEnd::Cleared; }).FirstAsync(playing.Token()),
        WaitQuitAsync(playing.Token()),   // Esc -> "Return to the title?" -> Yes = Quit
    })).second;
    playing.Cancel();
    if (end == PlayEnd::Quit) co_return SceneResult::Title;

    m_cleared = true;                                 // "Clear!"
    co_await Scene().input.Submit().FirstAsync(ct);   // Submit -> title
    co_return SceneResult::Title;
}
```

What happens when you press Space? Follow the lines:

1. the `Submit` line: not while the popup asks → `m_counter.Add()` (the rule itself lives in the model, `Counter::Add`)
2. the model tells `Scored` → the `Scored` line → the view model pops the number
3. at the goal the model tells `Cleared` → the flow's `WhenAny` wakes up → "Clear!" → Submit → title

The framework calls nothing behind your back inside a scene (no per-object `Update` / `OnEnable` / `OnDestroy`): it runs
the stages of `CoreLoop::RunAsync` in order and calls `Draw()` to draw. So what a scene does is written in `OnRunAsync`,
and nowhere else.

## Thin on purpose

This is also why the framework is thin. It fixes only what every game repeats: what happens **between** scenes. What
happens **inside** a scene is left to each game, and is written in that one function.

| Fixed by the framework | Left to the game |
| --- | --- |
| MetaGame → `CoreLoop<TResult>::RunAsync` (cover → prepare → uncover → run → cover) | the scene's world, rules, UI, sound |
| hand-written DI: `AppContext` (app) / `SceneContext` (scene), non-copyable, passed by reference | your own containers next to them |
| input as R3 streams, with two guarantees | which features exist and how they are split |
| async flow with `co_await` (R3Cpp) | |

A rhythm battle, a defense game with hundreds of units and a story game need different structures inside a scene, so
the framework does not force one. A way to split is recommended below and used by the sample. A shared helper for the
inside of scenes is added only after two games show the same pattern.

## How a game is written

```cpp
enum class SceneResult { Title, Ingame, Quit };          // 1. where to go next

class TitleLoop final : public ExeFramework::CoreLoop<SceneResult>   // 2. one core loop per scene
{
    R3::UniTask<SceneResult> OnRunAsync(R3::CancellationToken ct) override
    {
        co_return co_await R3::Observable<>::Merge(      //    Submit -> ingame, Cancel -> quit: the first one wins
            Scene().input.Submit().Select([](auto) { return SceneResult::Ingame; }),
            Scene().input.Cancel().Select([](auto) { return SceneResult::Quit; })).FirstAsync(ct);
    }
};

R3::UniTask<> MetaGame::RunAsync(R3::CancellationToken ct)  // 3. the order of scenes (your game's own script)
{
    SceneResult next = SceneResult::Title;
    while (next != SceneResult::Quit)
    {
        switch (next)
        {
        case SceneResult::Title:  { TitleLoop loop;  next = co_await loop.RunAsync(m_app, ct); break; }
        case SceneResult::Ingame: { IngameLoop loop; next = co_await loop.RunAsync(m_app, ct); break; }
        default: next = SceneResult::Quit; break;
        }
    }
}

void Main()                                                // 4. run
{
    ExeFramework::RunApp({}, [](ExeFramework::AppContext& app, R3::CancellationToken ct) -> R3::UniTask<> {
        MetaGame game{ app };
        co_await game.RunAsync(ct);
    });
}
```

The same readability one level up: `MetaGame::RunAsync` is the whole game's order of scenes, and
`CoreLoop::RunAsync` is what every scene goes through.

Input guarantees (same as exe-unity-framework): a press in the frame you subscribed is ignored (one press is never
handled twice), and when the scene ends every input stream completes as canceled (leftover subscriptions are released).

## Inside a scene (recommended)

- **One feature = Model / ViewModel / View** — rules / what to show and its animation / drawing (`sample/Ingame/Counter/`).
  The model knows nothing about input or drawing; it tells what happened through streams (`Scored`, `Cleared`).
- **`OnRunAsync` is the scene's start:** the cycles on top, the flow below. It only wires; logic goes into the features.
- **One line = one cycle:** `stream.Where(condition).Subscribe(what to do)`. Put the condition in `Where`, not inside the
  handler, so the line reads "when …, only if …, do …".
- **When the list grows,** group it by feature with a blank line and a comment. Don't move it into other functions: the
  moment it is split, "one function shows the whole scene" is gone.
- **Waiting for two things at once** (playing vs. quitting from the pause popup): `UniTask<>::WhenAny` + a linked
  `CancellationTokenSource` that stops the other one. Let each side return a value (an enum) and branch on the value,
  not on the index.

A new feature = a new folder + a few lines at the top of `OnRunAsync` and in `Draw`. If a core loop grows heavy, the
cause is usually a feature without its own Model / ViewModel / View.

## What is in it

```
framework/ExeFramework/   RunApp · AppContext · SceneContext · CoreLoop · InputManager · LoadingScreen  (~500 lines)
sample/                   MetaGame · Title · Ingame (Counter = Model / ViewModel / View) · ConfirmPopup · --autoplay
```

## Build

Requirements: Windows, Visual Studio 2022+ (MSVC), CMake 3.24+, [OpenSiv3D 0.6.16](https://siv3d.github.io/).

1. Siv3D is found at `-DSIV3D_DIR`, `C:/Siv3D_0.6.16`, or the `SIV3D_0_6_16` environment variable.
2. Siv3D's engine resources are not in this repository: copy the `engine` folder of any Siv3D project into `App/engine`,
   or pass `-DSIV3D_ENGINE_DIR=<a Siv3D project>/App/engine`.
3. R3Cpp is fetched from GitHub (tag `v0.1.2`). Use `-DR3CPP_SOURCE_DIR=<path>` for a local checkout.

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DSIV3D_ENGINE_DIR=<path>/App/engine
cmake --build build
cd App && "ExeFrameworkSample(debug).exe" --autoplay
```

`--autoplay` presses the keys by itself (title → ingame → +3 → pause → No → +7 clear → title → ingame → pause → Yes →
title → quit). In Debug builds R3Cpp's built-in diagnostics write `App/R3CppReport.txt` at exit.

Use it in your game: `add_subdirectory(exe-cpp-framework)` with `-DEXE_FRAMEWORK_BUILD_SAMPLE=OFF`, link
`ExeFramework::ExeFramework`, and build your exe with `exe_framework_add_game(<target> APP_DIR <dir> SOURCES ...)`.

## Related

- [arimu-cpp-framework](https://github.com/jungminna03/arimu-cpp-framework) — the fuller version (resource / sound / UI
  managers) that my game Project Arimu runs on.

## License

MIT. Siv3D and R3Cpp have their own MIT licenses.
