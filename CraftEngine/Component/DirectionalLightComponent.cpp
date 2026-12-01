#include "DirectionalLightComponent.h"
#include <Graphics/Renderer.h>
#include <Math/Transform.h>
#include <GameFramework/Actor.h>

namespace Craft
{
	void DirectionalLightComponent::Draw()
	{
		LightComponent::Draw();

		// 액터의 앞방향을 빛의 방향으로.
		auto forward = GetOwner()->GetTransform().Forward();

		// 렌더러에 라이트 속성 제출.
		Renderer::Get().SubmitDirectionalLight(forward, color, intensity);
	}
}