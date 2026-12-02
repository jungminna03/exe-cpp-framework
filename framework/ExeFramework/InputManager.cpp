#include "ExeFramework/InputManager.hpp"

namespace ExeFramework
{
	InputManager::InputManager(InputSimulator& simulator)
		: m_simulator{ simulator }
		, m_submitStream{ IgnoreSubscribeFrame(m_submit) }
		, m_cancelStream{ IgnoreSubscribeFrame(m_cancel) }
		, m_pauseStream{ IgnoreSubscribeFrame(m_pause) }
	{
		R3::Observable<>::EveryUpdate().Subscribe([this](R3::Unit) { Poll(); }).AddTo(m_bag);
	}

	InputManager::~InputManager()
	{
		m_bag.Dispose();
		// Guarantee 2: the scene ended. Complete (not Dispose) so that late subscribers are told too.
		const R3::Result ended = R3::Result::Failure(R3::OperationCanceledException{ "The scene ended, so its input streams ended." });
		m_submit.OnCompleted(ended);
		m_cancel.OnCompleted(ended);
		m_pause.OnCompleted(ended);
	}

	void InputManager::Poll()
	{
		bool submit = KeyEnter.down() || KeySpace.down();
		bool cancel = KeyEscape.down();
		bool pause = KeyEscape.down();
		if (const auto gamepad = XInput(0); gamepad.isConnected())
		{
			submit = submit || gamepad.buttonA.down();
			cancel = cancel || gamepad.buttonB.down();
			pause = pause || gamepad.buttonStart.down();
		}
		for (const InputAction action : m_simulator.TakePending())
		{
			submit = submit || (action == InputAction::Submit);
			cancel = cancel || (action == InputAction::Cancel);
			pause = pause || (action == InputAction::Pause);
		}

		if (submit)
		{
			m_submit.OnNext(R3::Unit::Default);
		}
		if (cancel)
		{
			m_cancel.OnNext(R3::Unit::Default);
		}
		if (pause)
		{
			m_pause.OnNext(R3::Unit::Default);
		}
	}

	// Guarantee 1: remember the frame of each subscription and drop values from that same frame.
	R3::Observable<R3::Unit> InputManager::IgnoreSubscribeFrame(const R3::Subject<R3::Unit>& subject)
	{
		return R3::Observable<>::Defer([subject] {
			const std::int64_t subscribedFrame = R3::ObservableSystem::DefaultFrameProvider()->GetFrameCount();
			return subject.Where([subscribedFrame](R3::Unit) {
				return R3::ObservableSystem::DefaultFrameProvider()->GetFrameCount() != subscribedFrame;
			});
		});
	}
}
