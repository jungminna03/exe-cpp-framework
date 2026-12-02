#pragma once

#include "ExeFramework/AppContext.hpp"

namespace ExeFramework
{
	struct AppSettings
	{
		String title = U"exe-cpp-framework game";
		Size sceneSize{ 1280, 720 };
		ColorF background{ 0.08, 0.09, 0.13 };

		// R3Cpp's built-in diagnostics (Debug: on, writes R3CppReport.txt at exit).
		R3::DiagnosticsOptions diagnostics{};
	};

	// The game: gets the app container and a token canceled when the window closes. Return to quit.
	using GameMain = std::function<R3::UniTask<>(AppContext& app, R3::CancellationToken cancellationToken)>;

	// The window, R3 (frame / time), the AppContext and the main loop.
	//   void Main()
	//   {
	//       ExeFramework::RunApp({}, [](ExeFramework::AppContext& app, R3::CancellationToken ct) -> R3::UniTask<> {
	//           MetaGame game{ app };
	//           co_await game.RunAsync(ct);
	//       });
	//   }
	void RunApp(const AppSettings& settings, GameMain gameMain);
}
