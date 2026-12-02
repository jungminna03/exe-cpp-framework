#include "ExeFramework/RunApp.hpp"

namespace ExeFramework
{
	void RunApp(const AppSettings& settings, GameMain gameMain)
	{
		Window::SetTitle(settings.title);
		Scene::SetResizeMode(ResizeMode::Keep);
		Scene::Resize(settings.sceneSize);
		Window::SetStyle(WindowStyle::Sizable);
		Window::Resize(settings.sceneSize);
		Scene::SetBackground(settings.background);
		System::SetTerminationTriggers(UserAction::CloseButtonClicked); // Esc belongs to the game

		if (!FontAsset::IsRegistered(FrameworkFontName))
		{
			FontAsset::Register(FrameworkFontName, FontMethod::MSDF, 48, Typeface::CJK_Regular_KR);
		}

		R3::Siv3D::Setup(settings.diagnostics);
		R3::ObservableSystem::RegisterUnhandledExceptionHandler([](std::exception_ptr error) {
			Logger << U"[R3] unhandled: " << Unicode::FromUTF8(R3::ExceptionMessage(error));
		});

		{
			R3::CancellationTokenSource lifetime;
			AppContext app;
			app.loading.CoverInstantly();
			R3::UniTask<> game = gameMain(app, lifetime.Token());

			while (!game.IsCompleted() && System::Update())
			{
				R3::Siv3D::Update(); // timers, frame work, coroutines, input streams
				app.Draw();
			}

			lifetime.Cancel(); // window closed: everything still waiting ends as canceled
			if (game.Status() == R3::UniTaskStatus::Faulted)
			{
				try
				{
					game.GetResult();
				}
				catch (const std::exception& e)
				{
					Logger << U"[ExeFramework] the game ended with an exception: " << Unicode::FromUTF8(e.what());
				}
			}
			game.Forget();
		} // the AppContext ends before the diagnostics report

		R3::Siv3D::Shutdown(); // release R3's providers, then write R3CppReport.txt (when diagnostics are on)
	}
}
