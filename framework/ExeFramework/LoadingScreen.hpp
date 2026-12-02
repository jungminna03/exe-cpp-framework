#pragma once

#include "ExeFramework/Common.hpp"

namespace ExeFramework
{
	// Covers the screen while scenes change. One per app (AppContext). CoreLoop::RunAsync uses it:
	//   ShowAsync -> (new scene, PrepareAsync) -> HideAsync
	class LoadingScreen
	{
	public:
		double fadeSeconds = 0.2;
		double minShowSeconds = 0.4; // stays at least this long, so a fast load does not flicker

		LoadingScreen() = default;
		LoadingScreen(const LoadingScreen&) = delete;
		LoadingScreen& operator=(const LoadingScreen&) = delete;

		// Covers (fade in). Returns at once if already covered.
		R3::UniTask<> ShowAsync(R3::CancellationToken cancellationToken);

		// Uncovers (fade out) after minShowSeconds. Returns at once if not covered.
		R3::UniTask<> HideAsync(R3::CancellationToken cancellationToken);

		// Covers instantly (the first frame of the game).
		void CoverInstantly();

		bool IsShown() const noexcept { return m_shown; }
		void Draw() const;

	private:
		R3::UniTask<> FadeAsync(double from, double to, R3::CancellationToken cancellationToken);

		bool m_shown = false;
		double m_alpha = 0.0;
		double m_shownAt = 0.0;
	};
}
