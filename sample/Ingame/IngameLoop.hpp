#pragma once

#include <ExeFramework/ExeFramework.hpp>
#include "Common/ConfirmPopup.hpp"
#include "Ingame/Counter/Counter.hpp"
#include "Ingame/Counter/CounterView.hpp"
#include "Ingame/Counter/CounterViewModel.hpp"
#include "SceneResult.hpp"

namespace Sample
{
	// Ingame: press Submit 10 times to clear. Esc = "Return to the title?".
	//
	// Read OnRunAsync and you have the whole scene:
	//   - top:    the cycles that run for the whole scene, one per line (stream -> what to do)
	//   - bottom: the flow, top to bottom (co_await input and events, co_return where to go)
	// Each feature keeps its rules and looks in its own Model / ViewModel / View (Ingame/Counter/); OnRunAsync only wires them.
	class IngameLoop final : public ExeFramework::CoreLoop<SceneResult>
	{
	public:
		void Draw() const override;

	protected:
		R3::UniTask<SceneResult> OnRunAsync(R3::CancellationToken cancellationToken) override;

	private:
		enum class PlayEnd { Cleared, Quit };

		Counter m_counter{ 10 };
		CounterViewModel m_counterViewModel{ m_counter };
		CounterView m_counterView;
		ConfirmPopup m_popup;
		bool m_cleared = false;

		R3::UniTask<PlayEnd> WaitQuitAsync(R3::CancellationToken cancellationToken);
	};
}
