#pragma once

#include "ExeFramework/Common.hpp"

namespace ExeFramework
{
	enum class InputAction
	{
		Submit,
		Cancel,
		Pause,
	};

	// Presses queued by code (autoplay, tests). The current scene's InputManager takes them on its next frame.
	class InputSimulator
	{
	public:
		void Press(InputAction action) { m_pending.push_back(action); }
		Array<InputAction> TakePending() { return std::exchange(m_pending, {}); }

	private:
		Array<InputAction> m_pending;
	};

	// One per scene (SceneContext). Each input action is an R3 stream that ticks once per press.
	//
	//   co_await input.Pause().FirstAsync(ct);                                          // wait once
	//   co_await R3::Observable<>::Merge(input.Submit().Select(...),
	//                                    input.Cancel().Select(...)).FirstAsync(ct);    // the first of several
	//   input.Submit().Subscribe(...).AddTo(bag);                                       // every time
	//
	// Guarantees (same as exe-unity-framework), so the caller does not have to care:
	//   1. A press in the frame you subscribed is ignored: one press is never handled twice
	//      (the Esc that opened a popup does not also close it).
	//   2. When the scene ends, every stream completes as canceled: leftover subscriptions are released,
	//      and a pending FirstAsync ends as canceled.
	class InputManager
	{
	public:
		explicit InputManager(InputSimulator& simulator);
		InputManager(const InputManager&) = delete;
		InputManager& operator=(const InputManager&) = delete;
		~InputManager();

		R3::Observable<R3::Unit> Submit() const { return m_submitStream; } // Enter / Space, pad A
		R3::Observable<R3::Unit> Cancel() const { return m_cancelStream; } // Esc, pad B
		R3::Observable<R3::Unit> Pause() const { return m_pauseStream; }   // Esc, pad Start

	private:
		void Poll();
		static R3::Observable<R3::Unit> IgnoreSubscribeFrame(const R3::Subject<R3::Unit>& subject);

		InputSimulator& m_simulator;
		R3::Subject<R3::Unit> m_submit;
		R3::Subject<R3::Unit> m_cancel;
		R3::Subject<R3::Unit> m_pause;
		R3::Observable<R3::Unit> m_submitStream;
		R3::Observable<R3::Unit> m_cancelStream;
		R3::Observable<R3::Unit> m_pauseStream;
		R3::DisposableBag m_bag;
	};
}
