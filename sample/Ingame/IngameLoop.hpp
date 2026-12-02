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
	// The split this repository recommends inside a scene (the framework does not force it):
	//   - one feature = Model (rules) / ViewModel (what to show, animations) / View (drawing)   -> Ingame/Counter/
	//   - the core loop keeps only the flow (OnRunAsync) and the connections (Connect: input -> model -> view model)
	// A new feature = a new folder + a few lines in Connect / Draw.
	class IngameLoop final : public ExeFramework::CoreLoop<SceneResult>
	{
	public:
		void Draw() const override;

	protected:
		R3::UniTask<SceneResult> OnRunAsync(R3::CancellationToken cancellationToken) override;

	private:
		Counter m_counter{ 10 };
		CounterViewModel m_counterViewModel{ m_counter };
		CounterView m_counterView;
		ConfirmPopup m_popup;
		bool m_cleared = false;

		void Connect(R3::DisposableBag& subscriptions);
		R3::UniTask<R3::Unit> WaitQuitAsync(R3::CancellationToken cancellationToken);
	};
}
