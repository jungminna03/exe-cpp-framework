#pragma once

#include <ExeFramework/ExeFramework.hpp>
#include "SceneResult.hpp"

namespace Sample
{
	// Title: Submit (Enter / Space) = start, Cancel (Esc) = quit.
	class TitleLoop final : public ExeFramework::CoreLoop<SceneResult>
	{
	public:
		void Draw() const override;

	protected:
		R3::UniTask<SceneResult> OnRunAsync(R3::CancellationToken cancellationToken) override;
	};
}
