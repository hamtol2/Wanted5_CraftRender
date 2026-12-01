#pragma once

#include <Component/Component.h>
#include <Math/Vector3.h>

namespace Craft
{
	class LightComponent : public Component
	{
	public:
		LightComponent() = default;
		virtual ~LightComponent() = default;

		inline float GetIntensity() const { return intensity; }
		inline Vector3 GetColor() const { return color; }
		
		inline void SetIntensity(float newIntensity)
		{
			intensity = newIntensity;
		}

		inline void SetColor(const Vector3& newColor) 
		{
			color = newColor;
		}

	protected:

		// 빛 색상.
		Vector3 color = Vector3::One;

		// 빛 세기(0 ~ 1)
		float intensity = 1.0f;
	};
}