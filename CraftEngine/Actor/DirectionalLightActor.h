#pragma once

#include <GameFramework/Actor.h>

namespace Craft
{
	class DirectionalLightActor : public Actor
	{
	public:
		DirectionalLightActor() = default;
		virtual ~DirectionalLightActor() = default;

	private:
		// 초기화 처리.
		virtual void Initialized() override;

		virtual void Tick(float deltaTime) override;
	};
}