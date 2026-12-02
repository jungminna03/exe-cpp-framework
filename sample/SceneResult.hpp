#pragma once

namespace Sample
{
	// What a core loop returns when it ends: where to go next. MetaGame runs that core loop.
	// Adding a scene: one value here + one case in MetaGame::RunAsync.
	enum class SceneResult
	{
		Title,
		Ingame,
		Quit,
	};
}
