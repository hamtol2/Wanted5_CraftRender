#include "TestLevel.h"
#include "TestActor.h"
#include <Component/TransformComponent.h>
#include <Component/StaticMeshComponent.h>
#include <Component/CameraMovementComponent.h>
#include <Component/DirectionalLightComponent.h>

#include <Actor/CameraActor.h>
#include <Actor/DirectionalLightActor.h>

#include <Graphics/StaticMesh.h>
#include <Graphics/Material.h>
#include <Graphics/AssetManager.h>

using namespace Craft;
void TestLevel::Initialized()
{
	Level::Initialized();

	// 리소스 생성.
	auto triangle = StaticMesh::CreateTriangleMesh();
	auto quad = StaticMesh::CreateQuadMesh();

	// 머티리얼 생성.
	auto defaultMaterial = std::make_shared<DefaultMaterial>();
	auto textureMappingMaterial
		= std::make_shared<TextureMappingMaterial>(
			"Textures/T_Earth_D.ctexture",
			"Textures/T_Earth_N.ctexture",
			"Textures/T_Earth_S.ctexture"
		);

	textureMappingMaterial->SetSpecularStrength(1.0f);

	// 애셋 로드 테스트.
	//auto meshAsset = AssetManager::Get().LoadMesh("Meshes/Sphere.cmesh");
	const auto sphereMesh = StaticMesh::LoadFromFile("Meshes/Sphere.cmesh");

	// 액터 생성.
	auto left = SpawnActor<TestActor>();
	left->GetTransform().scale = Vector3::One * 0.4f;
	left->GetTransform().position.x = 0.0f;
	
	// 액터에 스태틱 메시 설정.
	left->GetComponent<StaticMeshComponent>()->SetStaticMesh(sphereMesh);
	
	// 셰이더 설정.
	left->GetComponent<StaticMeshComponent>()->SetMaterial(textureMappingMaterial);

	//auto right = SpawnActor<TestActor>();
	//right->GetTransform().scale = Vector3::One * 0.4f;
	//right->GetTransform().position.x = 0.5f;
	//right->GetTransform().position.z = -1.0f;
	//
	//// 액터에 메시 설정 - 삼각형 메시.
	//auto rightMeshComponennt = right->GetComponent<StaticMeshComponent>();
	//rightMeshComponennt->SetStaticMesh(triangle);
	//rightMeshComponennt->SetMaterial(defaultMaterial);

	// 카메라.
	auto camera = SpawnActor<CameraActor>();
	camera->AddComponent<CameraMovementComponent>();
	camera->GetTransform().position.z = -2.0f;

	// 방향광 액터 추가.
	auto light = SpawnActor<DirectionalLightActor>();
	auto lightComponent = light->GetComponent<DirectionalLightComponent>();
	lightComponent->SetColor(Vector3(1.0f, 0.9f, 0.8f));
}

//void TestLevel::Draw()
//{
//	Level::Draw();
//
//	// 화면 너비/높이 얻기.
//	float width = static_cast<float>(Engine::Get().GetClientWidth());
//	float height = static_cast<float>(Engine::Get().GetClientHeight());
//
//	if (width == 0.0f || height == 0.0f)
//	{
//		return;
//	}
//
//	// 뷰 행렬 제출.
//	Vector3 eye(-0.5f, 0.0f, -5.0f);
//	Vector3 target = eye + Vector3::Forward;
//	Matrix4 view = Matrix4::LookAt(eye, target, Vector3::Up);
//
//	// 투영 변환 행렬 제출.
//	Matrix4 projection = Matrix4::Perspective(
//		60.0f,
//		width,
//		height,
//		0.1f,
//		1000.0f
//	);
//	
//	Renderer::Get().SubmitCamera(view, projection);
//}
