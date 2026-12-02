# exe-cpp-framework

🌏 [English](README.md) · **한국어** · [日本語](README.ja.md)

소규모 게임을 빠르게 만들 수 있는 유니티 프레임워크 [exe-unity-framework](https://github.com/jungminna03/exe-unity-framework)의
**얇은** C++판입니다. 이 위에서 게임을 어떻게 짜는지 감을 잡을 수 있을 만큼만 구현했습니다. 두 라이브러리로 만들었습니다.

- **[R3Cpp](https://github.com/jungminna03/R3Cpp)** — Cysharp/R3 + UniTask 비동기 모델의 C++판 (리액티브 스트림 + `co_await`)
- **[Siv3D](https://github.com/Siv3D/OpenSiv3D)** (OpenSiv3D 0.6.16) — C++ 게임 엔진

## 일부러 얇게

프레임워크는 모든 게임에서 반복되는 것, 곧 **씬과 씬 사이**만 정합니다. **씬 안**에서 일어나는 일은 게임마다 맡깁니다.

| 프레임워크가 정함 | 게임이 정함 |
| --- | --- |
| MetaGame → `CoreLoop<TResult>::RunAsync` (덮기 → 준비 → 걷기 → 실행 → 덮기) | 씬의 세계 · 규칙 · UI · 소리 |
| 손으로 하는 의존성 주입: `AppContext`(앱) / `SceneContext`(씬). 복사 금지, 참조로 넘김 | 그 옆에 두는 게임만의 컨테이너 |
| 입력 = R3 스트림 (보장 두 가지) | 어떤 기능이 있고 어떻게 나눌지 |
| `co_await` 비동기 흐름 (R3Cpp) | |

리듬 전투, 유닛이 수백인 디펜스, 스토리 게임은 씬 안에 필요한 구조가 서로 다르므로 프레임워크가 하나로 강제하지 않습니다.
권장하는 나누는 법은 아래에 적어 두었고 샘플이 그대로 씁니다. 씬 안을 위한 공통 장치는 게임 두 개에서 같은 패턴이 반복된 뒤에만 넣습니다.

## 게임을 짜는 법

```cpp
enum class SceneResult { Title, Ingame, Quit };          // 1. 다음에 갈 곳

class TitleLoop final : public ExeFramework::CoreLoop<SceneResult>   // 2. 씬마다 코어 루프 하나
{
    R3::UniTask<SceneResult> OnRunAsync(R3::CancellationToken ct) override
    {
        co_return co_await R3::Observable<>::Merge(      //    씬의 흐름을 위에서 아래로
            Scene().input.Submit().Select([](R3::Unit) { return SceneResult::Ingame; }),
            Scene().input.Cancel().Select([](R3::Unit) { return SceneResult::Quit; })).FirstAsync(ct);
    }
};

R3::UniTask<> MetaGame::RunAsync(R3::CancellationToken ct)  // 3. 씬 순서 (그 게임만의 대본)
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

void Main()                                                // 4. 실행
{
    ExeFramework::RunApp({}, [](ExeFramework::AppContext& app, R3::CancellationToken ct) -> R3::UniTask<> {
        MetaGame game{ app };
        co_await game.RunAsync(ct);
    });
}
```

입력 보장 (exe-unity-framework와 같음): 구독한 그 프레임의 누름은 버립니다 (한 번 누른 것이 두 번 처리되지 않음).
씬이 끝나면 모든 입력 스트림이 취소로 끝납니다 (남은 구독이 풀림).

## 씬 안 (권장)

- **기능 하나 = Model / ViewModel / View** — 규칙 / 보여 줄 것과 연출 / 그리기 (`sample/Ingame/Counter/`)
- **코어 루프에는 두 가지만 남깁니다:**
  - `OnRunAsync`의 **흐름**: 입력 · 시간 · 모델 이벤트를 `co_await`로 기다리고, 결과를 `co_return`
  - **연결** (입력 → 모델 → 뷰모델): 함수 안 지역 `R3::DisposableBag`에 넣음 → `OnRunAsync`가 끝나면 같이 풀림
- **두 가지를 동시에 기다릴 때** (플레이 vs 일시 정지 창에서 그만두기): `UniTask<>::WhenAny` + 연결된
  `CancellationTokenSource`로 진 쪽을 멈춤

```cpp
R3::UniTask<SceneResult> IngameLoop::OnRunAsync(R3::CancellationToken ct)
{
    R3::DisposableBag subscriptions;   // 씬 내내 도는 연결
    Connect(subscriptions);

    const auto playing = R3::CancellationTokenSource::CreateLinkedTokenSource({ ct });
    const int finished = (co_await R3::UniTask<>::WhenAny(std::vector<R3::UniTask<R3::Unit>>{
        m_counter.Cleared().FirstAsync(playing.Token()),   // 목표 달성
        WaitQuitAsync(playing.Token()),                    // Esc → "타이틀로?" → 예
    })).first;
    playing.Cancel();
    if (finished == 1) co_return SceneResult::Title;

    m_cleared = true;
    co_await Scene().input.Submit().FirstAsync(ct);
    co_return SceneResult::Title;
}
```

새 기능 = 새 폴더 하나 + `Connect` / `Draw`에 몇 줄. 코어 루프가 무거워졌다면 보통 Model / ViewModel / View를 갖지 못한 기능이 있다는 뜻입니다.

## 들어 있는 것

```
framework/ExeFramework/   RunApp · AppContext · SceneContext · CoreLoop · InputManager · LoadingScreen  (약 500줄)
sample/                   MetaGame · Title · Ingame (Counter = Model / ViewModel / View) · ConfirmPopup · --autoplay
```

## 빌드

필요한 것: Windows, Visual Studio 2022+ (MSVC), CMake 3.24+, [OpenSiv3D 0.6.16](https://siv3d.github.io/).

1. Siv3D는 `-DSIV3D_DIR`, `C:/Siv3D_0.6.16`, 환경 변수 `SIV3D_0_6_16` 순으로 찾습니다.
2. Siv3D 엔진 리소스는 이 저장소에 없습니다. 아무 Siv3D 프로젝트의 `engine` 폴더를 `App/engine`에 복사하거나
   `-DSIV3D_ENGINE_DIR=<Siv3D 프로젝트>/App/engine`을 넘깁니다.
3. R3Cpp는 GitHub에서 받습니다 (태그 `v0.1.2`). 로컬 사본을 쓰려면 `-DR3CPP_SOURCE_DIR=<경로>`.

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DSIV3D_ENGINE_DIR=<경로>/App/engine
cmake --build build
cd App && "ExeFrameworkSample(debug).exe" --autoplay
```

`--autoplay`는 키를 스스로 누릅니다 (타이틀 → 인게임 → +3 → 일시 정지 → 아니오 → +7 클리어 → 타이틀 → 인게임 → 일시 정지 → 예 → 타이틀 → 종료).
디버그 빌드에서는 R3Cpp 내장 진단이 끝날 때 `App/R3CppReport.txt`를 씁니다.

내 게임에서 쓰기: `-DEXE_FRAMEWORK_BUILD_SAMPLE=OFF`로 `add_subdirectory(exe-cpp-framework)` 하고,
`ExeFramework::ExeFramework`를 링크한 뒤 `exe_framework_add_game(<target> APP_DIR <dir> SOURCES ...)`로 exe를 만듭니다.

## 관련

- [arimu-cpp-framework](https://github.com/jungminna03/arimu-cpp-framework) — 리소스 · 사운드 · UI 매니저까지 갖춘 판. 제 게임 Project Arimu가 이 위에서 돕니다.

## 라이선스

MIT. Siv3D와 R3Cpp는 각자의 MIT 라이선스를 따릅니다.
