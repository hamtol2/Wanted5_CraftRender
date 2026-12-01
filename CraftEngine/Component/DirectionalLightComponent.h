#pragma once

#include <Component/LightComponent.h>

namespace Craft
{
	class DirectionalLightComponent : public LightComponent
	{
	public:
		DirectionalLightComponent() = default;
		~DirectionalLightComponent() = default;

	private:
		virtual void Draw() override;
	};
}