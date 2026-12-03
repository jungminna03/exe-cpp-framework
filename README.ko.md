# exe-cpp-framework

🌏 [English](README.md) · **한국어** · [日本語](README.ja.md)

소규모 게임을 빠르게 만들 수 있는 유니티 프레임워크 [exe-unity-framework](https://github.com/jungminna03/exe-unity-framework)의
**얇은** C++판입니다. 이 위에서 게임을 어떻게 짜는지 감을 잡을 수 있을 만큼만 구현했습니다. 두 라이브러리로 만들었습니다.

- **[R3Cpp](https://github.com/jungminna03/R3Cpp)** — Cysharp/R3 + UniTask 비동기 모델의 C++판 (리액티브 스트림 + `co_await`)
- **[Siv3D](https://github.com/Siv3D/OpenSiv3D)** (OpenSiv3D 0.6.16) — C++ 게임 엔진

## 함수 하나를 읽으면 씬 전체가 보임

핵심은 가독성입니다. 씬의 `OnRunAsync` 하나를 열면 그 씬이 하는 일이 전부 두 부분으로 들어 있습니다.

- **위: 주기 목록** — 씬 내내 도는 것들. 한 줄 = 스트림 하나와 거기 등록한 함수 ("이게 일어나면 이걸 한다")라서,
  기능 하나가 도는 주기를 그 줄만 보고 따로 판단할 수 있습니다.
- **아래: 흐름** — 위에서 아래로. 입력 · 시간 · 모델 이벤트를 `co_await`로 기다리고, 다음에 갈 곳을 `co_return`.

```cpp
R3::UniTask<SceneResult> IngameLoop::OnRunAsync(R3::CancellationToken ct)
{
    // ---- 씬 내내 도는 주기: 한 줄 = 스트림 -> 할 일 ----
    R3::DisposableBag whileRunning;   // 이 함수가 끝나면 같이 풀림
    const auto notAsking = [this](auto) { return !m_popup.IsOpen(); };

    // 카운터: Submit -> +1 -> 숫자가 튐
    Scene().input.Submit().Where(notAsking).Subscribe([this] { m_counter.Add(); }).AddTo(whileRunning);
    m_counter.Scored().Subscribe([this](int score) { m_counterViewModel.OnScored(score); }).AddTo(whileRunning);
    R3::Observable<>::EveryUpdate().Subscribe([this] { m_counterViewModel.Advance(Scene::DeltaTime()); }).AddTo(whileRunning);

    // ---- 흐름: 위에서 아래로 ----
    // 목표에 닿거나, 일시 정지 창에서 "예"를 누를 때까지 플레이. 먼저 끝난 쪽이 이기고 다른 쪽은 취소
    const auto playing = R3::CancellationTokenSource::CreateLinkedTokenSource({ ct });
    const PlayEnd end = (co_await R3::UniTask<>::WhenAny(std::vector{
        m_counter.Cleared().Select([](auto) { return PlayEnd::Cleared; }).FirstAsync(playing.Token()),
        WaitQuitAsync(playing.Token()),   // Esc -> "타이틀로?" -> 예 = Quit
    })).second;
    playing.Cancel();
    if (end == PlayEnd::Quit) co_return SceneResult::Title;

    m_cleared = true;                                 // "Clear!"
    co_await Scene().input.Submit().FirstAsync(ct);   // Submit -> 타이틀
    co_return SceneResult::Title;
}
```

Space를 누르면 무슨 일이 일어날까요? 줄을 따라가면 됩니다.

1. `Submit` 줄: 팝업이 묻는 중이 아니면 → `m_counter.Add()` (규칙 자체는 모델 `Counter::Add`에 있음)
2. 모델이 `Scored`로 알림 → `Scored` 줄 → 뷰모델이 숫자를 튀게 함
3. 목표에 닿으면 모델이 `Cleared`로 알림 → 흐름의 `WhenAny`가 깨어남 → "Clear!" → Submit → 타이틀

프레임워크는 씬 안에서 몰래 부르는 것이 없습니다 (오브젝트마다 도는 `Update` · `OnEnable` · `OnDestroy` 없음).
`CoreLoop::RunAsync`의 단계를 차례대로 돌리고, 그리기용 `Draw()`만 부릅니다. 그래서 씬이 하는 일은 `OnRunAsync`에만 적혀 있습니다.

## 일부러 얇게

프레임워크가 얇은 것도 이 때문입니다. 프레임워크는 모든 게임에서 반복되는 것, 곧 **씬과 씬 사이**만 정합니다.
**씬 안**에서 일어나는 일은 게임마다 맡기고, 그 함수 하나에 적습니다.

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
        co_return co_await R3::Observable<>::Merge(      //    Submit -> 인게임, Cancel -> 종료: 먼저 눌린 쪽
            Scene().input.Submit().Select([](auto) { return SceneResult::Ingame; }),
            Scene().input.Cancel().Select([](auto) { return SceneResult::Quit; })).FirstAsync(ct);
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

한 단계 위에서도 같은 가독성입니다. `MetaGame::RunAsync` 하나가 게임 전체의 씬 순서이고, `CoreLoop::RunAsync` 하나가 모든 씬이 거치는 과정입니다.

입력 보장 (exe-unity-framework와 같음): 구독한 그 프레임의 누름은 버립니다 (한 번 누른 것이 두 번 처리되지 않음).
씬이 끝나면 모든 입력 스트림이 취소로 끝납니다 (남은 구독이 풀림).

## 씬 안 (권장)

- **기능 하나 = Model / ViewModel / View** — 규칙 / 보여 줄 것과 연출 / 그리기 (`sample/Ingame/Counter/`).
  모델은 입력도 그리기도 모르고, 일어난 일을 스트림(`Scored` · `Cleared`)으로 알립니다.
- **`OnRunAsync`가 씬의 start입니다:** 위에 주기 목록, 아래에 흐름. 여기서는 잇기만 하고 로직은 기능 쪽에 둡니다.
- **한 줄 = 주기 하나:** `스트림.Where(조건).Subscribe(할 일)`. 조건은 핸들러 안 `if`가 아니라 `Where`에 넣어서,
  그 줄이 "언제 · 어떤 때만 · 무엇을"로 읽히게 합니다.
- **목록이 길어지면** 기능별로 빈 줄과 주석으로 묶습니다. 다른 함수로 빼지 않습니다: 쪼개는 순간 "함수 하나에 씬 전체가 보임"이 사라집니다.
- **두 가지를 동시에 기다릴 때** (플레이 vs 일시 정지 창에서 그만두기): `UniTask<>::WhenAny` + 연결된
  `CancellationTokenSource`로 진 쪽을 멈춥니다. 양쪽이 값(enum)을 돌려주게 하고, 순서 번호가 아니라 그 값으로 가릅니다.

새 기능 = 새 폴더 하나 + `OnRunAsync` 위쪽과 `Draw`에 몇 줄. 코어 루프가 무거워졌다면 보통 Model / ViewModel / View를 갖지 못한 기능이 있다는 뜻입니다.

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
