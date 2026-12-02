#include <ExeFramework/ExeFramework.hpp>
#include "MetaGame.hpp"

namespace Sample
{
	// `--autoplay`: presses keys by itself through the whole sample, then quits.
	// Used to check the flow (and R3Cpp's diagnostics report) without a person:
	//   title -> ingame -> +3 -> pause -> No -> +7 (clear) -> title -> ingame -> pause -> Yes -> title -> quit
	R3::UniTask<> AutoPlayAsync(ExeFramework::AppContext& app, R3::CancellationToken cancellationToken)
	{
		using enum ExeFramework::InputAction;
		const Array<std::pair<double, ExeFramework::InputAction>> script = {
			{ 1.5, Submit },                                    // title -> ingame
			{ 1.5, Submit }, { 0.3, Submit }, { 0.3, Submit },  // +3
			{ 0.6, Pause }, { 0.8, Cancel },                    // pause -> No
			{ 0.6, Submit }, { 0.3, Submit }, { 0.3, Submit }, { 0.3, Submit },
			{ 0.3, Submit }, { 0.3, Submit }, { 0.3, Submit },  // +7 -> clear
			{ 1.0, Submit },                                    // -> title
			{ 1.5, Submit },                                    // title -> ingame
			{ 1.5, Pause }, { 0.8, Submit },                    // pause -> Yes -> title
			{ 1.5, Cancel },                                    // quit
		};
		for (const auto& [waitSeconds, action] : script)
		{
			co_await R3::UniTask<>::Delay(R3::TimeSpan{ waitSeconds }, cancellationToken);
			app.inputSimulator.Press(action);
		}
	}
}

void Main()
{
	ExeFramework::AppSettings settings;
	settings.title = U"exe-cpp-framework sample";

	const bool autoplay = System::GetCommandLineArgs().contains(U"--autoplay");

	ExeFramework::RunApp(settings, [autoplay](ExeFramework::AppContext& app, R3::CancellationToken ct) -> R3::UniTask<> {
		if (autoplay)
		{
			Sample::AutoPlayAsync(app, ct).Forget();
		}
		Sample::MetaGame game{ app };
		co_await game.RunAsync(ct);
	});
}
