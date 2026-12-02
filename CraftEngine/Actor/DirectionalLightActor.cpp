#include "DirectionalLightActor.h"
#include <Component/DirectionalLightComponent.h>
#include <Math/Transform.h>

namespace Craft
{
	void DirectionalLightActor::Initialized()
	{
		Actor::Initialized();

		// 회전 설정.
		GetTransform().rotation = Vector3(45.0f, 0.0f, 0.0f);

		// 라이트 컴포넌트 추가.
		auto lightComponent = AddComponent<DirectionalLightComponent>();
		lightComponent->SetColor(Vector3(1.0f, 1.0f, 1.0f));
		lightComponent->SetIntensity(0.8f);
	}

	void DirectionalLightActor::Tick(float deltaTime)
	{
		Actor::Tick(deltaTime);

		// 테스트 회전.
		//GetTransform().rotation.y += 90.0f * deltaTime;
	}
}