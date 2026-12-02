#pragma once

#include <ExeFramework/ExeFramework.hpp>

namespace Sample
{
	// Model: the feature's rule ("reach the goal"). No drawing, no input: the core loop connects those.
	class Counter
	{
	public:
		explicit Counter(int goal)
			: m_goal{ goal } {}

		// +1 (ignored after the goal). Tells Scored(), and Cleared() when the goal is reached.
		void Add()
		{
			if (IsCleared())
			{
				return;
			}
			++m_score;
			m_scored.OnNext(m_score);
			if (IsCleared())
			{
				m_cleared.OnNext(R3::Unit::Default);
			}
		}

		int Score() const noexcept { return m_score; }
		int Goal() const noexcept { return m_goal; }
		bool IsCleared() const noexcept { return m_score >= m_goal; }

		R3::Observable<int> Scored() const { return m_scored.AsObservable(); }
		R3::Observable<R3::Unit> Cleared() const { return m_cleared.AsObservable(); }

	private:
		int m_goal;
		int m_score = 0;
		R3::Subject<int> m_scored;
		R3::Subject<R3::Unit> m_cleared;
	};
}
