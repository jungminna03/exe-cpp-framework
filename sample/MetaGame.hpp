#pragma once

#include <ExeFramework/ExeFramework.hpp>
#include "SceneResult.hpp"

namespace Sample
{
	// The whole game: a shallow state machine over scenes. State = core loop, transition = the SceneResult it returns.
	// This is the game's own script, not framework code: hard-code it freely.
	class MetaGame
	{
	public:
		explicit MetaGame(ExeFramework::AppContext& app)
			: m_app{ app } {}

		R3::UniTask<> RunAsync(R3::CancellationToken cancellationToken);

	private:
		ExeFramework::AppContext& m_app;
	};
}
