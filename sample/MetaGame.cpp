#include "MetaGame.hpp"
#include "Ingame/IngameLoop.hpp"
#include "Title/TitleLoop.hpp"

namespace Sample
{
	R3::UniTask<> MetaGame::RunAsync(R3::CancellationToken cancellationToken)
	{
		SceneResult next = SceneResult::Title; // the first scene
		while (next != SceneResult::Quit)
		{
			switch (next)
			{
			case SceneResult::Title:
			{
				TitleLoop loop;
				next = co_await loop.RunAsync(m_app, cancellationToken);
				break;
			}
			case SceneResult::Ingame:
			{
				IngameLoop loop;
				next = co_await loop.RunAsync(m_app, cancellationToken);
				break;
			}
			default:
				next = SceneResult::Quit;
				break;
			}
		}
	}
}
