#pragma once

#include <memory>	// 스마트 포인터 사용을 위해.
#include <string>	// 텍스처 경로 등 문자열 사용을 위해.

namespace Craft
{
	// 전방 선언.
	class Shader;
	class Texture;

	class Material
	{
	public:
		Material() = default;
		virtual ~Material() = default;

		// 순수 가상 함수.
		virtual void Bind() const = 0;
	};

	// Default 셰이더를 사용하는 머티리얼.
	class DefaultMaterial /*final*/ : public Material
	{
	public:
		DefaultMaterial();
		~DefaultMaterial() = default;

	private:
		// 필수 가상 함수 구현.
		virtual void Bind() const override;

	private:
		// 셰이더.
		std::shared_ptr<Shader> shader;
	};

	// TextureMapping 셰이더를 사용하는 머티리얼.
	class TextureMappingMaterial /*final*/ : public Material
	{
	public:
		TextureMappingMaterial(const std::string& texturePath);
		TextureMappingMaterial(
			const std::string& texturePath,
			const std::string& specularTexturePath
		);
		TextureMappingMaterial(
			const std::string& texturePath,
			const std::string& normalTexturePath,
			const std::string& specularTexturePath
		);
		~TextureMappingMaterial();

		// Setter.
		void SetSpecularStrength(float newStrength);
		void SetSpecularPower(float newPower);

	private:
		virtual void Bind() const override;

	private:
		// 상수 버퍼 생성 및 업데이트 함수.
		void CreateMaterialBuffer();
		void UpdateMaterialBuffer() const;

	private:
		// 셰이더.
		std::shared_ptr<Shader> shader;

		// 텍스처.
		std::shared_ptr<Texture> texture;			// BaseColor.
		std::shared_ptr<Texture> normalTexture;			// BaseColor.
		std::shared_ptr<Texture> specularTexture;	// Specular.

		// 스페큘러 적용에 사용할 속성.
		float specularStrength = 1.0f;
		float specularPower = 32.0f;

		// 속성을 전달하는데 사용할 버퍼.
		ID3D11Buffer* materialBuffer = nullptr;
	};
}