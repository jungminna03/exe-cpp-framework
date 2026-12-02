#pragma once

#include "ExeFramework/AppContext.hpp"

namespace ExeFramework
{
	// One scene's container (exe-unity-framework: SceneScope). CoreLoop::RunAsync makes it when the scene starts and
	// destroys it when the scene ends, under the loading screen, so everything inside ends with the scene.
	// Passed by reference; it cannot be copied.
	//
	// Only the input is here. Things that live as long as one scene (its world, UI, sounds ...) are members of your
	// core loop, or of your own scene container.
	class SceneContext
	{
	public:
		explicit SceneContext(AppContext& appContext)
			: app{ appContext }
			, input{ appContext.inputSimulator } {}

		SceneContext(const SceneContext&) = delete;
		SceneContext& operator=(const SceneContext&) = delete;

		~SceneContext()
		{
			m_lifetime.Cancel(); // first: anything still waiting inside the scene ends as canceled
		}

		AppContext& app;
		InputManager input;

		// Canceled when the scene ends (C#: destroyCancellationToken).
		R3::CancellationToken Token() const noexcept { return m_lifetime.Token(); }

	private:
		R3::CancellationTokenSource m_lifetime;
	};
}
