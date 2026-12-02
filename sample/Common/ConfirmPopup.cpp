#include "Common/ConfirmPopup.hpp"

namespace Sample
{
	R3::UniTask<bool> ConfirmPopup::AskAsync(const ExeFramework::InputManager& input, String message, R3::CancellationToken cancellationToken)
	{
		m_message = std::move(message);
		m_open = true;

		bool answer = false;
		try
		{
			// Two keys: the first answer wins (FirstAsync drops the other subscription).
			answer = co_await R3::Observable<>::Merge(
				input.Submit().Select([](R3::Unit) { return true; }),
				input.Cancel().Select([](R3::Unit) { return false; })).FirstAsync(cancellationToken);
		}
		catch (...)
		{
			m_open = false;
			throw;
		}
		m_open = false;
		co_return answer;
	}

	void ConfirmPopup::Draw() const
	{
		if (!m_open)
		{
			return;
		}
		Scene::Rect().draw(ColorF{ 0.0, 0.5 });
		const RectF panel{ Arg::center = Scene::CenterF(), 560, 240 };
		panel.rounded(16).draw(ColorF{ 0.12, 0.13, 0.20 }).drawFrame(2, ColorF{ 0.7, 0.75, 1.0 });
		const Font& font = FontAsset(ExeFramework::FrameworkFontName);
		font(m_message).drawAt(30, panel.center().movedBy(0, -36), ColorF{ 1.0 });
		font(U"Enter / Space : Yes      Esc : No").drawAt(22, panel.center().movedBy(0, 52), ColorF{ 0.8, 0.85, 1.0 });
	}
}
