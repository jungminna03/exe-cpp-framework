#pragma once

#include "Ingame/Counter/CounterViewModel.hpp"

namespace Sample
{
	// View: draws the ViewModel. Nothing else.
	class CounterView
	{
	public:
		void Draw(const CounterViewModel& viewModel) const
		{
			const Vec2 center = Scene::CenterF();
			const ColorF ring = viewModel.IsCleared() ? ColorF{ 1.0, 0.85, 0.3 } : ColorF{ 0.55, 0.75, 1.0 };
			Circle{ center, 120 }.drawArc(0, Math::TwoPi * viewModel.Progress(), 0, 14, ring);
			FontAsset(ExeFramework::FrameworkFontName)(viewModel.Text()).drawAt(56 * viewModel.Scale(), center, ColorF{ 1.0 });
		}
	};
}
