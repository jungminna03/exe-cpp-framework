#include "Title/TitleLoop.hpp"

using namespace std::chrono_literals;

namespace Sample
{
	R3::UniTask<SceneResult> TitleLoop::OnRunAsync(R3::CancellationToken cancellationToken)
	{
		// Turn the inputs into "where to go", then take the first one.
		co_return co_await R3::Observable<>::Merge(
			Scene().input.Submit().Select([](R3::Unit) { return SceneResult::Ingame; }),
			Scene().input.Cancel().Select([](R3::Unit) { return SceneResult::Quit; })).FirstAsync(cancellationToken);
	}

	void TitleLoop::Draw() const
	{
		const Font& font = FontAsset(ExeFramework::FrameworkFontName);
		font(U"exe-cpp-framework").drawAt(64, Scene::CenterF().movedBy(0, -80), ColorF{ 1.0 });
		font(U"Siv3D + R3Cpp").drawAt(28, Scene::CenterF().movedBy(0, -20), ColorF{ 0.75, 0.8, 1.0 });
		const double blink = 0.55 + 0.45 * Periodic::Sine0_1(1.6s);
		font(U"Enter / Space : Start      Esc : Quit").drawAt(26, Scene::CenterF().movedBy(0, 110), ColorF{ 1.0, blink });
	}
}
