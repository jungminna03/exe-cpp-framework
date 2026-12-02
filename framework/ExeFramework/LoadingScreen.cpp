#include "ExeFramework/LoadingScreen.hpp"

namespace ExeFramework
{
	R3::UniTask<> LoadingScreen::ShowAsync(R3::CancellationToken cancellationToken)
	{
		if (m_shown)
		{
			co_return;
		}
		m_shown = true;
		co_await FadeAsync(0.0, 1.0, cancellationToken);
		m_shownAt = Scene::Time();
	}

	R3::UniTask<> LoadingScreen::HideAsync(R3::CancellationToken cancellationToken)
	{
		if (!m_shown)
		{
			co_return;
		}
		const double remain = minShowSeconds - (Scene::Time() - m_shownAt);
		if (remain > 0.0)
		{
			co_await R3::UniTask<>::Delay(R3::TimeSpan{ remain }, cancellationToken);
		}
		co_await FadeAsync(1.0, 0.0, cancellationToken);
		m_shown = false;
	}

	void LoadingScreen::CoverInstantly()
	{
		m_shown = true;
		m_alpha = 1.0;
		m_shownAt = Scene::Time();
	}

	R3::UniTask<> LoadingScreen::FadeAsync(double from, double to, R3::CancellationToken cancellationToken)
	{
		for (double t = 0.0; t < fadeSeconds; t += Scene::DeltaTime())
		{
			m_alpha = Math::Lerp(from, to, t / fadeSeconds);
			co_await R3::UniTask<>::Yield(cancellationToken);
		}
		m_alpha = to;
	}

	void LoadingScreen::Draw() const
	{
		if (m_alpha <= 0.0)
		{
			return;
		}
		Scene::Rect().draw(ColorF{ 0.04, 0.04, 0.07, m_alpha });
		const int dots = static_cast<int>(Scene::Time() * 3) % 4;
		FontAsset(FrameworkFontName)(U"Loading" + String(dots, U'.')).drawAt(28, Scene::CenterF(), ColorF{ 1.0, m_alpha });
	}
}
