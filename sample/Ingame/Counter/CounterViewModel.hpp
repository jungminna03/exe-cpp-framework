#pragma once

#include "Ingame/Counter/Counter.hpp"

namespace Sample
{
	// ViewModel: what the View shows, and its animation. Reads the model; the core loop feeds it events and time.
	class CounterViewModel
	{
	public:
		explicit CounterViewModel(const Counter& counter)
			: m_counter{ counter } {}

		void OnScored(int) { m_pop = 1.0; } // the number pops when it goes up
		void Advance(double deltaTime) { m_pop = Max(m_pop - deltaTime * 4.0, 0.0); }

		String Text() const { return U"{} / {}"_fmt(m_counter.Score(), m_counter.Goal()); }
		double Scale() const { return 1.0 + 0.35 * EaseOutCubic(m_pop); }
		double Progress() const { return static_cast<double>(m_counter.Score()) / m_counter.Goal(); }
		bool IsCleared() const { return m_counter.IsCleared(); }

	private:
		const Counter& m_counter;
		double m_pop = 0.0;
	};
}
