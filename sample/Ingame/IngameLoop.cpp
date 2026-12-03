#include "Ingame/IngameLoop.hpp"

namespace Sample
{
	R3::UniTask<SceneResult> IngameLoop::OnRunAsync(R3::CancellationToken cancellationToken)
	{
		// ---- Cycles for the whole scene: one line = stream -> what to do. Released when this function returns ----
		R3::DisposableBag whileRunning;
		const auto notAsking = [this](auto) { return !m_popup.IsOpen(); }; // while the popup asks, Submit is its "Yes"

		// Counter: Submit -> +1 -> the number pops
		Scene().input.Submit().Where(notAsking).Subscribe([this] { m_counter.Add(); }).AddTo(whileRunning);
		m_counter.Scored().Subscribe([this](int score) { m_counterViewModel.OnScored(score); }).AddTo(whileRunning);
		R3::Observable<>::EveryUpdate().Subscribe([this] { m_counterViewModel.Advance(Scene::DeltaTime()); }).AddTo(whileRunning);

		// ---- Flow: top to bottom ----

		// Play until the goal, or until "Yes" in the pause popup. The first one wins; the other is canceled.
		const auto playing = R3::CancellationTokenSource::CreateLinkedTokenSource({ cancellationToken });
		const PlayEnd end = (co_await R3::UniTask<>::WhenAny(std::vector{
			m_counter.Cleared().Select([](auto) { return PlayEnd::Cleared; }).FirstAsync(playing.Token()),
			WaitQuitAsync(playing.Token()), // Esc -> "Return to the title?" -> Yes = Quit
		})).second;
		playing.Cancel();
		if (end == PlayEnd::Quit)
		{
			co_return SceneResult::Title;
		}

		m_cleared = true;                                             // "Clear!"
		co_await Scene().input.Submit().FirstAsync(cancellationToken); // Submit -> title
		co_return SceneResult::Title;
	}

	// Esc -> "Return to the title?". Yes -> Quit. No -> wait for Esc again.
	R3::UniTask<IngameLoop::PlayEnd> IngameLoop::WaitQuitAsync(R3::CancellationToken cancellationToken)
	{
		while (true)
		{
			co_await Scene().input.Pause().FirstAsync(cancellationToken);
			if (co_await m_popup.AskAsync(Scene().input, U"Return to the title?", cancellationToken))
			{
				co_return PlayEnd::Quit;
			}
		}
	}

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
