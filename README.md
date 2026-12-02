# exe-cpp-framework

🌏 **English** · [한국어](README.ko.md) · [日本語](README.ja.md)

The **thin** C++ version of [exe-unity-framework](https://github.com/jungminna03/exe-unity-framework) — a framework for
building small games quickly — with just enough code to see how a game is written on it. Made with two libraries:

- **[R3Cpp](https://github.com/jungminna03/R3Cpp)** — Cysharp/R3 + the UniTask async model in C++ (reactive streams + `co_await`)
- **[Siv3D](https://github.com/Siv3D/OpenSiv3D)** (OpenSiv3D 0.6.16) — the C++ game engine

## Thin on purpose

The framework fixes only what every game repeats: what happens **between** scenes. What happens **inside** a scene is left
to each game.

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
        co_return co_await R3::Observable<>::Merge(      //    the scene's flow, top to bottom
            Scene().input.Submit().Select([](R3::Unit) { return SceneResult::Ingame; }),
            Scene().input.Cancel().Select([](R3::Unit) { return SceneResult::Quit; })).FirstAsync(ct);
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

Input guarantees (same as exe-unity-framework): a press in the frame you subscribed is ignored (one press is never
handled twice), and when the scene ends every input stream completes as canceled (leftover subscriptions are released).

## Inside a scene (recommended)

- **One feature = Model / ViewModel / View** — rules / what to show and its animation / drawing (`sample/Ingame/Counter/`)
- **The core loop keeps only two things:**
  - the **flow** in `OnRunAsync`: `co_await` input, time and model events; `co_return` the result
  - the **connections** (input → model → view model) in a local `R3::DisposableBag`, released when `OnRunAsync` returns
- **Waiting for two things at once** (playing vs. quitting from the pause popup): `UniTask<>::WhenAny` + a linked
  `CancellationTokenSource` that stops the other one

```cpp
R3::UniTask<SceneResult> IngameLoop::OnRunAsync(R3::CancellationToken ct)
{
    R3::DisposableBag subscriptions;   // connections for the whole scene
    Connect(subscriptions);

    const auto playing = R3::CancellationTokenSource::CreateLinkedTokenSource({ ct });
    const int finished = (co_await R3::UniTask<>::WhenAny(std::vector<R3::UniTask<R3::Unit>>{
        m_counter.Cleared().FirstAsync(playing.Token()),   // reach the goal
        WaitQuitAsync(playing.Token()),                    // Esc -> "Return to the title?" -> Yes
    })).first;
    playing.Cancel();
    if (finished == 1) co_return SceneResult::Title;

    m_cleared = true;
    co_await Scene().input.Submit().FirstAsync(ct);
    co_return SceneResult::Title;
}
```

A new feature = a new folder + a few lines in `Connect` / `Draw`. If a core loop grows heavy, the cause is usually a
feature without its own Model / ViewModel / View.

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
