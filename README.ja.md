# exe-cpp-framework

🌏 [English](README.md) · [한국어](README.ko.md) · **日本語**

小規模なゲームを素早く作るための Unity フレームワーク [exe-unity-framework](https://github.com/jungminna03/exe-unity-framework) の
**薄い** C++ 版です。この上でゲームをどう書くかがつかめる分だけを実装しました。2 つのライブラリで作っています。

- **[R3Cpp](https://github.com/jungminna03/R3Cpp)** — Cysharp/R3 + UniTask の非同期モデルの C++ 版(リアクティブストリーム + `co_await`)
- **[Siv3D](https://github.com/Siv3D/OpenSiv3D)**(OpenSiv3D 0.6.16)— C++ のゲームエンジン

## 関数を 1 つ読めばシーン全体が見える

要は読みやすさです。シーンの `OnRunAsync` を 1 つ開けば、そのシーンがすることが 2 つの部分にすべて入っています。

- **上: サイクルの一覧** — シーンの間ずっと動くもの。1 行 = ストリーム 1 つとそこに登録した関数(「これが起きたら、これをする」)なので、
  機能 1 つが回るサイクルをその行だけで切り分けて判断できます。
- **下: 流れ** — 上から下へ。入力・時間・モデルのイベントを `co_await` で待ち、次に行く先を `co_return`。

```cpp
R3::UniTask<SceneResult> IngameLoop::OnRunAsync(R3::CancellationToken ct)
{
    // ---- シーンの間ずっと回るサイクル: 1 行 = ストリーム -> すること ----
    R3::DisposableBag whileRunning;   // この関数が終わると一緒に解放
    const auto notAsking = [this](auto) { return !m_popup.IsOpen(); };

    // カウンター: Submit -> +1 -> 数字が弾む
    Scene().input.Submit().Where(notAsking).Subscribe([this] { m_counter.Add(); }).AddTo(whileRunning);
    m_counter.Scored().Subscribe([this](int score) { m_counterViewModel.OnScored(score); }).AddTo(whileRunning);
    R3::Observable<>::EveryUpdate().Subscribe([this] { m_counterViewModel.Advance(Scene::DeltaTime()); }).AddTo(whileRunning);

    // ---- 流れ: 上から下へ ----
    // 目標に届くか、ポーズ画面で「はい」を押すまでプレイ。先に終わった方が勝ち、もう一方はキャンセル
    const auto playing = R3::CancellationTokenSource::CreateLinkedTokenSource({ ct });
    const PlayEnd end = (co_await R3::UniTask<>::WhenAny(std::vector{
        m_counter.Cleared().Select([](auto) { return PlayEnd::Cleared; }).FirstAsync(playing.Token()),
        WaitQuitAsync(playing.Token()),   // Esc -> 「タイトルに戻る?」 -> はい = Quit
    })).second;
    playing.Cancel();
    if (end == PlayEnd::Quit) co_return SceneResult::Title;

    m_cleared = true;                                 // "Clear!"
    co_await Scene().input.Submit().FirstAsync(ct);   // Submit -> タイトル
    co_return SceneResult::Title;
}
```

Space を押すと何が起きるか? 行をたどるだけです。

1. `Submit` の行: ポップアップが聞いている最中でなければ → `m_counter.Add()`(ルールそのものはモデル `Counter::Add` にある)
2. モデルが `Scored` で知らせる → `Scored` の行 → ビューモデルが数字を弾ませる
3. 目標に届くとモデルが `Cleared` で知らせる → 流れの `WhenAny` が起きる → "Clear!" → Submit → タイトル

フレームワークはシーンの中で裏から呼ぶものがありません(オブジェクトごとの `Update`・`OnEnable`・`OnDestroy` はなし)。
`CoreLoop::RunAsync` の段階を順に進め、描画用の `Draw()` を呼ぶだけです。だからシーンがすることは `OnRunAsync` にだけ書いてあります。

## あえて薄く

フレームワークが薄いのもこのためです。フレームワークが決めるのは、どのゲームでも繰り返すもの、つまり**シーンとシーンの間**だけです。
**シーンの中**で起きることは各ゲームに任せ、その関数 1 つに書きます。

| フレームワークが決める | ゲームが決める |
| --- | --- |
| MetaGame → `CoreLoop<TResult>::RunAsync`(覆う → 準備 → 外す → 実行 → 覆う) | シーンの世界・ルール・UI・サウンド |
| 手書きの依存性注入: `AppContext`(アプリ)/ `SceneContext`(シーン)。コピー不可、参照で渡す | その横に置くゲーム独自のコンテナ |
| 入力 = R3 ストリーム(2 つの保証) | どんな機能があり、どう分けるか |
| `co_await` の非同期フロー(R3Cpp) | |

リズムバトル、ユニットが数百いるディフェンス、ストーリーゲームでは、シーンの中に必要な構造が違うため、フレームワークは 1 つに強制しません。
推奨する分け方は下に書いてあり、サンプルがそのまま使っています。シーンの中のための共通の仕組みは、2 つのゲームで同じパターンが繰り返されてから入れます。

## ゲームの書き方

```cpp
enum class SceneResult { Title, Ingame, Quit };          // 1. 次に行く先

class TitleLoop final : public ExeFramework::CoreLoop<SceneResult>   // 2. シーンごとにコアループ 1 つ
{
    R3::UniTask<SceneResult> OnRunAsync(R3::CancellationToken ct) override
    {
        co_return co_await R3::Observable<>::Merge(      //    Submit -> インゲーム、Cancel -> 終了: 先に押された方
            Scene().input.Submit().Select([](auto) { return SceneResult::Ingame; }),
            Scene().input.Cancel().Select([](auto) { return SceneResult::Quit; })).FirstAsync(ct);
    }
};

R3::UniTask<> MetaGame::RunAsync(R3::CancellationToken ct)  // 3. シーンの順番(そのゲームだけの台本)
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

void Main()                                                // 4. 実行
{
    ExeFramework::RunApp({}, [](ExeFramework::AppContext& app, R3::CancellationToken ct) -> R3::UniTask<> {
        MetaGame game{ app };
        co_await game.RunAsync(ct);
    });
}
```

1 段上でも同じ読みやすさです。`MetaGame::RunAsync` 1 つがゲーム全体のシーンの順番で、`CoreLoop::RunAsync` 1 つがすべてのシーンが通る過程です。

入力の保証(exe-unity-framework と同じ): 購読したそのフレームの入力は捨てます(1 回の入力が 2 回処理されない)。
シーンが終わると、すべての入力ストリームがキャンセルで終わります(残った購読が解放される)。

## シーンの中(推奨)

- **機能 1 つ = Model / ViewModel / View** — ルール / 見せるものと演出 / 描画(`sample/Ingame/Counter/`)。
  モデルは入力も描画も知らず、起きたことをストリーム(`Scored`・`Cleared`)で知らせます。
- **`OnRunAsync` がシーンの start です:** 上にサイクルの一覧、下に流れ。ここではつなぐだけで、ロジックは機能の側に置きます。
- **1 行 = サイクル 1 つ:** `ストリーム.Where(条件).Subscribe(すること)`。条件はハンドラ内の `if` ではなく `Where` に入れ、
  その行が「いつ・どんなときだけ・何を」と読めるようにします。
- **一覧が長くなったら**機能ごとに空行とコメントでまとめます。別の関数に出しません: 分けた瞬間に「関数 1 つでシーン全体が見える」が消えます。
- **2 つを同時に待つとき**(プレイ vs ポーズ画面からやめる): `UniTask<>::WhenAny` + リンクした
  `CancellationTokenSource` で負けた方を止めます。両方が値(enum)を返すようにし、番号ではなくその値で分岐します。

新しい機能 = 新しいフォルダ 1 つ + `OnRunAsync` の上と `Draw` に数行。コアループが重くなったら、たいてい Model / ViewModel / View を持たない機能があるということです。

## 中身

```
framework/ExeFramework/   RunApp · AppContext · SceneContext · CoreLoop · InputManager · LoadingScreen (約 500 行)
sample/                   MetaGame · Title · Ingame (Counter = Model / ViewModel / View) · ConfirmPopup · --autoplay
```

## ビルド

必要なもの: Windows、Visual Studio 2022+(MSVC)、CMake 3.24+、[OpenSiv3D 0.6.16](https://siv3d.github.io/)。

1. Siv3D は `-DSIV3D_DIR`、`C:/Siv3D_0.6.16`、環境変数 `SIV3D_0_6_16` の順に探します。
2. Siv3D のエンジンリソースはこのリポジトリにありません。任意の Siv3D プロジェクトの `engine` フォルダを `App/engine` にコピーするか、
   `-DSIV3D_ENGINE_DIR=<Siv3D プロジェクト>/App/engine` を渡します。
3. R3Cpp は GitHub から取得します(タグ `v0.1.2`)。ローカルのコピーを使うには `-DR3CPP_SOURCE_DIR=<パス>`。

```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DSIV3D_ENGINE_DIR=<パス>/App/engine
cmake --build build
cd App && "ExeFrameworkSample(debug).exe" --autoplay
```

`--autoplay` は自分でキーを押します(タイトル → インゲーム → +3 → ポーズ → いいえ → +7 クリア → タイトル → インゲーム → ポーズ → はい → タイトル → 終了)。
デバッグビルドでは R3Cpp 組み込みの診断が終了時に `App/R3CppReport.txt` を書きます。

自分のゲームで使う: `-DEXE_FRAMEWORK_BUILD_SAMPLE=OFF` で `add_subdirectory(exe-cpp-framework)` し、
`ExeFramework::ExeFramework` をリンクして `exe_framework_add_game(<target> APP_DIR <dir> SOURCES ...)` で exe を作ります。

## 関連

- [arimu-cpp-framework](https://github.com/jungminna03/arimu-cpp-framework) — リソース・サウンド・UI マネージャーまで揃えた版。自作ゲーム Project Arimu がこの上で動いています。

## ライセンス

MIT。Siv3D と R3Cpp はそれぞれの MIT ライセンスに従います。
