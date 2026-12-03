#pragma once

#include "ExeFramework/SceneContext.hpp"

namespace ExeFramework
{
	// One scene's flow (exe-unity-framework: CoreLoop). MetaGame makes one and awaits RunAsync for "where next".
	//
	//   RunAsync: cover -> new SceneContext -> Construct -> PrepareAsync (behind the cover) -> uncover
	//             -> OnRunAsync (the scene's flow) -> cover -> the SceneContext ends -> return the result
	//
	// OnRunAsync is the scene's start: read it and you have the whole scene.
	//   - top:    the cycles that run for the whole scene, one line each (stream -> what to do), in a local R3::DisposableBag
	//   - bottom: the flow, top to bottom (wait for input / time / events with co_await, co_return where to go)
	//   R3::UniTask<SceneResult> OnRunAsync(R3::CancellationToken ct) override
	//   {
	//       co_return co_await R3::Observable<>::Merge(
	//           Scene().input.Submit().Select([](auto) { return SceneResult::Ingame; }),
	//           Scene().input.Cancel().Select([](auto) { return SceneResult::Quit; })).FirstAsync(ct);
	//   }
	// The framework calls nothing else inside a scene (no per-object Update / OnEnable): besides the stages below it only
	// calls Draw. So what a scene does is written in OnRunAsync and nowhere else.
	//
	// What happens inside a scene (its world, rules, UI) is the game's: the framework does not decide it.
	// README "Inside a scene" shows the split this repository recommends.
	template <class TResult>
	class CoreLoop : public ICoreLoopView
	{
	public:
		CoreLoop() = default;
		CoreLoop(const CoreLoop&) = delete;
		CoreLoop& operator=(const CoreLoop&) = delete;

		R3::UniTask<TResult> RunAsync(AppContext& app, R3::CancellationToken cancellationToken)
		{
			co_await app.loading.ShowAsync(cancellationToken); // covered (no-op if it already is)

			SceneContext scene{ app };
			const OnScreen onScreen{ *this, app, scene };
			Construct(scene);

			// Waits inside the scene also end when the scene ends.
			const auto linked = R3::CancellationTokenSource::CreateLinkedTokenSource({ cancellationToken, scene.Token() });
			co_await PrepareAsync(linked.Token());
			co_await app.loading.HideAsync(linked.Token());
			TResult result = co_await OnRunAsync(linked.Token());

			co_await app.loading.ShowAsync(cancellationToken); // cover before the scene goes away
			co_return result;
		} // the scene and everything in it end here, under the cover

		// Draws the scene (world + UI). Called every frame while it is on screen, also under the loading screen.
		void Draw() const override {}

	protected:
		// The current scene's container (valid from Construct until RunAsync returns).
		SceneContext& Scene() const { return *m_scene; }

		// Once, right after the SceneContext is made (C#: [Inject] Construct).
		virtual void Construct(SceneContext&) {}

		// Preparation behind the loading screen (data, building the world ...). The cover lifts after it.
		virtual R3::UniTask<> PrepareAsync(R3::CancellationToken) { return R3::UniTask<>::CompletedTask; }

		// The scene's flow once visible. Returns where to go next.
		virtual R3::UniTask<TResult> OnRunAsync(R3::CancellationToken cancellationToken) = 0;

	private:
		// While alive, this core loop is drawn every frame and Scene() works.
		class OnScreen
		{
		public:
			OnScreen(CoreLoop& loop, AppContext& app, SceneContext& scene)
				: m_loop{ loop }
				, m_app{ app }
			{
				m_loop.m_scene = &scene;
				m_app.m_onScreen = &m_loop;
			}

			OnScreen(const OnScreen&) = delete;
			OnScreen& operator=(const OnScreen&) = delete;

			~OnScreen()
			{
				m_loop.m_scene = nullptr;
				m_app.m_onScreen = nullptr;
			}

		private:
			CoreLoop& m_loop;
			AppContext& m_app;
		};

		SceneContext* m_scene = nullptr;
	};
}
