#pragma once

#include <ExeFramework/ExeFramework.hpp>

namespace Sample
{
	// A yes / no question drawn over the scene. Submit = yes, Cancel = no.
	// Not part of the framework (UI is the game's own): this is one simple way to write a popup with R3.
	class ConfirmPopup
	{
	public:
		bool IsOpen() const noexcept { return m_open; }

		// Opens, waits for the answer, closes (also when canceled).
		R3::UniTask<bool> AskAsync(const ExeFramework::InputManager& input, String message, R3::CancellationToken cancellationToken);

		void Draw() const;

	private:
		bool m_open = false;
		String m_message;
	};
}
