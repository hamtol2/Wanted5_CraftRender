#pragma once

#include <Math/Vector3.h>
#include <Math/Vector2.h>

namespace Craft
{
	// 메시의 기본 정보인 정점 구조체.
	struct Vertex
	{
		// 위치.
		Vector3 position;

		// 텍스처 좌표(UV).
		Vector2 uv;

		// 노멀(법선) - 면과 수직인 방향.
		Vector3 normal;

		// 탄젠트.
		Vector3 tangent;

		// 바이탄젠트.
		Vector3 bitangent;
	};
}
