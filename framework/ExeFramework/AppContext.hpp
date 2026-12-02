#pragma once

#include "ExeFramework/InputManager.hpp"
#include "ExeFramework/LoadingScreen.hpp"

namespace ExeFramework
{
	template <class TResult>
	class CoreLoop;

	// What is drawn every frame for the scene on screen. CoreLoop<T> implements it.
	class ICoreLoopView
	{
	public:
		virtual ~ICoreLoopView() = default;
		virtual void Draw() const = 0;
	};

	// The app-wide container (exe-unity-framework: RootLifetimeScope). RunApp makes one and passes it by reference.
	// It cannot be copied: a copy would duplicate what is inside.
	//
	// Only what every game needs is here. Your game's app-wide things (save data, settings, sound ...) go in your own
	// container that holds an AppContext&:
	//   struct GameContext { ExeFramework::AppContext& app; SaveData save; };
	class AppContext
	{
	public:
		AppContext() = default;
		AppContext(const AppContext&) = delete;
		AppContext& operator=(const AppContext&) = delete;

		LoadingScreen loading;
		InputSimulator inputSimulator;

		// Called by RunApp every frame: the scene on screen, then the loading screen over it.
		void Draw() const
		{
			if (m_onScreen)
			{
				m_onScreen->Draw();
			}
			loading.Draw();
		}

	private:
		template <class TResult>
		friend class CoreLoop;

		const ICoreLoopView* m_onScreen = nullptr; // set by CoreLoop::RunAsync while it runs
	};
}
