#include "Material.h"
#include "Shader.h"
#include "ShaderManager.h"
#include "Texture.h"
#include "TextureManager.h"
#include "Renderer.h"
#include <algorithm>

namespace Craft
{
	DefaultMaterial::DefaultMaterial()
		: shader(ShaderManager::Get().LoadShader(L"Default"))
	{
	}

	void DefaultMaterial::Bind() const
	{
		// 셰이더 바인딩.
		shader->Bind();
	}

	// -------- TextureMappingMaterial -------- //
	// 머티리얼 버퍼 선언.
	struct TextureMappingMaterialBufferData
	{
		// 스페큘러 텍스처 사용 여부.
		uint32_t useNormalMap = 0;
		uint32_t useSpecularMap = 0;
		float specularStrength = 1.0f;
		float specularPower = 32.0f;

		// 16바이트 정렬을 위해 패딩 추가.
		//float padding = 0.0f;
	};

	TextureMappingMaterial::TextureMappingMaterial(const std::string& texturePath)
		: shader(ShaderManager::Get().LoadShader(L"TextureMapping")),
		texture(TextureManager::Get().LoadTexture(texturePath))
	{
		// 상수 버퍼 생성.
		CreateMaterialBuffer();
	}

	TextureMappingMaterial::TextureMappingMaterial(
		const std::string& texturePath, 
		const std::string& specularTexturePath)
		: shader(ShaderManager::Get().LoadShader(L"TextureMapping")),
		texture(TextureManager::Get().LoadTexture(texturePath)),
		specularTexture(TextureManager::Get().LoadTexture(specularTexturePath))
	{
		// 상수 버퍼 생성.
		CreateMaterialBuffer();
	}

	TextureMappingMaterial::TextureMappingMaterial(
		const std::string& texturePath, 
		const std::string& normalTexturePath, 
		const std::string& specularTexturePath)
		: shader(ShaderManager::Get().LoadShader(L"TextureMapping")),
		texture(TextureManager::Get().LoadTexture(texturePath)),
		normalTexture(TextureManager::Get().LoadTexture(normalTexturePath)),
		specularTexture(TextureManager::Get().LoadTexture(specularTexturePath))
	{
		// 상수 버퍼 생성.
		CreateMaterialBuffer();
	}

	TextureMappingMaterial::~TextureMappingMaterial()
	{
		// 리소스 해제.
		SafeRelease(materialBuffer);
	}

	void TextureMappingMaterial::SetSpecularStrength(float newStrength)
	{
		// 전달된 값을 0~1사이의 값으로 고정해서 설정.
		// specularStrength는 퍼센티지를 나타냄.
		specularStrength = std::clamp(newStrength, 0.0f, 1.0f);
	}

	void TextureMappingMaterial::SetSpecularPower(float newPower)
	{
		specularPower = newPower <= 0.0f ? 0.0f : newPower;
	}

	void TextureMappingMaterial::Bind() const
	{
		shader->Bind();
		texture->Bind(0);

		// 노멀 맵 사용 중이면 바인딩.
		if (normalTexture)
		{
			normalTexture->Bind(1);
		}

		// 스페큘러 맵이 사용 중이면 바인딩.
		if (specularTexture)
		{
			specularTexture->Bind(2);
		}

		// 버퍼 바인딩.
		UpdateMaterialBuffer();

		// 컨텍스트 얻기.
		auto& context = Renderer::Get().GetContext();
		context.PSSetConstantBuffers(3, 1, &materialBuffer);
	}

	void TextureMappingMaterial::CreateMaterialBuffer()
	{
		// 버퍼 데이터 생성 및 설정.
		TextureMappingMaterialBufferData bufferData = {};
		bufferData.useNormalMap = normalTexture ? 1 : 0;
		bufferData.useSpecularMap = specularTexture ? 1 : 0;
		bufferData.specularStrength = specularStrength;
		bufferData.specularPower = specularPower;

		// 버퍼 구성 정보.
		D3D11_BUFFER_DESC bufferDesc = {};
		bufferDesc.ByteWidth = sizeof(TextureMappingMaterialBufferData);
		bufferDesc.Usage = D3D11_USAGE_DYNAMIC;
		bufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
		bufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

		// 버퍼에 저장할 데이터.
		D3D11_SUBRESOURCE_DATA initialData = {};
		initialData.pSysMem = &bufferData;

		// 장치 얻어오기.
		auto& device = Renderer::Get().GetDevice();

		ThrowIfFailed(device.CreateBuffer(
			&bufferDesc,
			&initialData,
			&materialBuffer
		), L"Failed to create material buffer");
	}

	void TextureMappingMaterial::UpdateMaterialBuffer() const
	{
		// 버퍼 데이터 생성 및 설정.
		TextureMappingMaterialBufferData bufferData = {};
		bufferData.useNormalMap = normalTexture ? 1 : 0;
		bufferData.useSpecularMap = specularTexture ? 1 : 0;
		bufferData.specularStrength = specularStrength;
		bufferData.specularPower = specularPower;

		// 컨텍스트 얻어오기.
		auto& context = Renderer::Get().GetContext();

		// 버퍼와 연결할 리소스 생성.
		D3D11_MAPPED_SUBRESOURCE mapped = {};

		// 버퍼와 연동.
		ThrowIfFailed(
			context.Map(materialBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped),
			L"Failed to map material buffer");

		// 업데이트 할 데이터 설정.
		std::memcpy(mapped.pData, &bufferData, sizeof(TextureMappingMaterialBufferData));

		// 버퍼와 연동 해제.
		context.Unmap(materialBuffer, 0);
	}
}