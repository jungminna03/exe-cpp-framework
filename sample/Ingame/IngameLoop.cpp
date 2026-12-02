#include "Ingame/IngameLoop.hpp"

namespace Sample
{
	// ---- Flow: the scene, top to bottom ----

	R3::UniTask<SceneResult> IngameLoop::OnRunAsync(R3::CancellationToken cancellationToken)
	{
		// 1) Connections that run for the whole scene. Released when this function returns.
		R3::DisposableBag subscriptions;
		Connect(subscriptions);

		// 2) Play until the goal, or quit from the pause popup. The first to finish wins and the other is canceled
		//    (after clearing, Esc no longer opens the popup).
		const auto playing = R3::CancellationTokenSource::CreateLinkedTokenSource({ cancellationToken });
		const int finished = (co_await R3::UniTask<>::WhenAny(std::vector<R3::UniTask<R3::Unit>>{
			m_counter.Cleared().FirstAsync(playing.Token()),
			WaitQuitAsync(playing.Token()),
		})).first;
		playing.Cancel();
		if (finished == 1)
		{
			co_return SceneResult::Title; // "Yes" in the pause popup
		}

		// 3) Cleared: Submit -> title
		m_cleared = true;
		co_await Scene().input.Submit().FirstAsync(cancellationToken);
		co_return SceneResult::Title;
	}

	// Esc -> "Return to the title?". Yes -> done. No -> wait for Esc again.
	R3::UniTask<R3::Unit> IngameLoop::WaitQuitAsync(R3::CancellationToken cancellationToken)
	{
		while (true)
		{
			co_await Scene().input.Pause().FirstAsync(cancellationToken);
			if (co_await m_popup.AskAsync(Scene().input, U"Return to the title?", cancellationToken))
			{
				co_return R3::Unit::Default;
			}
		}
	}

	// ---- Connections: input -> model -> view model ----

	void IngameLoop::Connect(R3::DisposableBag& subscriptions)
	{
		Scene().input.Submit().Subscribe([this](R3::Unit) {
			if (!m_popup.IsOpen()) // while the popup asks, Submit is its "Yes"
			{
				m_counter.Add();
			}
		}).AddTo(subscriptions);

		m_counter.Scored().Subscribe([this](int score) { m_counterViewModel.OnScored(score); }).AddTo(subscriptions);

		R3::Observable<>::EveryUpdate().Subscribe([this](R3::Unit) { m_counterViewModel.Advance(Scene::DeltaTime()); }).AddTo(subscriptions);
	}

	// ---- Drawing ----

	void IngameLoop::Draw() const
	{
		const Font& font = FontAsset(ExeFramework::FrameworkFontName);
		font(U"Enter / Space : +1      Esc : Pause").draw(24, Vec2{ 32, 24 }, ColorF{ 0.8, 0.85, 1.0 });
		m_counterView.Draw(m_counterViewModel);
		if (m_cleared)
		{
			font(U"Clear!   Enter / Space : Title").drawAt(34, Scene::CenterF().movedBy(0, 190), ColorF{ 1.0, 0.9, 0.4 });
		}
		m_popup.Draw();
	}
}
