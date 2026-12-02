#include "Renderer.h"
#include "StaticMesh.h"
#include "Material.h"

#include <Core/Win32Window.h>
#include <cstdint>
#include <cstring>
#include <cassert>

namespace Craft
{
	Renderer::Renderer(const Win32Window& window)
	{
		assert(!instance);

		// 전역 접근 변수 설정.
		instance = this;

		// Device/Context 생성.
		CreateDevices();

		// 스왑체인 생성.
		CreateSwapChain(window);

		// 렌더 타겟 뷰 생성.
		CreateRenderTargetView();

		// 뎁스 스텐실 뷰 생성.
		CreateDepthStencilView(window.GetWidth(), window.GetHeight());

		// 뷰포트 생성 및 바인딩.
		CreateViewport(window.GetWidth(), window.GetHeight());

		// 트랜스폼 버퍼 생성.
		CreateTransformBuffer();

		// 카메라 버퍼 생성.
		CreateCameraBuffer();

		// 라이트 버퍼 생성.
		CreateLightBuffer();
	}

	Renderer::~Renderer()
	{
		instance = nullptr;

		// 리소스 해제.
		SafeRelease(transformBuffer);
		SafeRelease(cameraBuffer);
		SafeRelease(lightBuffer);

		SafeRelease(depthStencilBuffer);
		SafeRelease(depthStencilView);
		SafeRelease(renderTargetView);

		SafeRelease(swapChain);
		SafeRelease(context);
		SafeRelease(device);
	}

	void Renderer::Draw(float red, float green, float blue, uint32_t vsync)
	{
		BeginScene(red, green, blue);
		DrawScene();
		EndScene(vsync);
	}

	void Renderer::Submit(
		const std::shared_ptr<StaticMesh>& mesh,
		const std::shared_ptr<Material>& material,
		const Matrix4& worldMatrix)
	{
		// 삽입할 렌더 명령 생성.
		RenderCommand command;
		command.worldMatrix = worldMatrix;
		command.mesh = mesh;
		command.material = material;

		// 렌더 목록에 추가.
		renderCommandList.emplace_back(command);
	}

	void Renderer::SubmitCamera(
		const Matrix4& viewMatrix,
		const Matrix4& projectionMatrix,
		const Vector3& cameraPosition)
	{
		cameraData.viewMatrix = viewMatrix;
		cameraData.projectionMatrix = projectionMatrix;
		cameraData.position = cameraPosition;
	}

	void Renderer::SubmitDirectionalLight(
		const Vector3& direction, 
		const Vector3& color, 
		float intensity)
	{
		// 데이터 설정.
		lightData.direction = direction;
		lightData.color = color;
		lightData.intensity = intensity;
	}

	void Renderer::OnResize(uint32_t width, uint32_t height)
	{
		// 원래 크기 확인.
		//DXGI_SWAP_CHAIN_DESC desc = {};
		//swapChain->GetDesc(&desc);

		// 렌더타겟뷰 해제.
		SafeRelease(renderTargetView);

		// DSV 해제.
		SafeRelease(depthStencilBuffer);
		SafeRelease(depthStencilView);

		// 백버퍼 크기 변경.
		ThrowIfFailed(swapChain->ResizeBuffers(
			2,
			width,
			height,
			DXGI_FORMAT_UNKNOWN,
			0
		), L"Failed to resize back buffer");

		//swapChain->GetDesc(&desc);

		// RTV 재생성.
		CreateRenderTargetView();

		// DSV 재생성.
		CreateDepthStencilView(width, height);

		// 뷰포트 크기 재설정.
		CreateViewport(width, height);
	}

	Renderer& Renderer::Get()
	{
		assert(instance);
		return *instance;
	}

	void Renderer::BeginScene(float red, float green, float blue)
	{
		// 그리기 준비.
		// 배경 지우기 및 그리기 대상 설정.
		context->OMSetRenderTargets(1, &renderTargetView, depthStencilView);

		const float backgroundColor[4] = { red, green, blue, 1.0f };
		context->ClearRenderTargetView(renderTargetView, backgroundColor);

		// 뎁스 스텐실 값 초기화.
		context->ClearDepthStencilView(
			depthStencilView,
			D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL,
			1.0f,
			0
		);

		// 뷰포트 설정.
		context->RSSetViewports(1, &viewport);
	}

	void Renderer::DrawScene()
	{
		// 정점 셰이더에 상수 버퍼(트랜스폼 버퍼) 바인딩.
		context->VSSetConstantBuffers(0, 1, &transformBuffer);

		// 카메라 버퍼 업데이트.
		UpdateCameraBuffer();

		// 정점 셰이더에 상수 버퍼(카메라 버퍼) 바인딩.
		context->VSSetConstantBuffers(1, 1, &cameraBuffer);
		context->PSSetConstantBuffers(1, 1, &cameraBuffer);

		// 라이트 버퍼 업데이트.
		UpdateLightBuffer();

		// 픽셀 셰이더에 상수 버퍼 바인딩.
		context->PSSetConstantBuffers(2, 1, &lightBuffer);

		// 렌더 명령 처리.
		for (const RenderCommand& command : renderCommandList)
		{
			DrawCommand(command);
		}

		// 렌더 명령 목록 정리.
		renderCommandList.clear();
	}

	void Renderer::DrawCommand(const RenderCommand& command)
	{
		// 메시 또는 머티리얼 설정이 안됐으면 종료.
		if (!command.mesh || !command.material)
		{
			return;
		}

		// 메시 바인딩.
		command.mesh->Bind();

		// 머티리얼 바인딩.
		command.material->Bind();

		// 트랜스폼 데이터 업데이트.
		UpdateTransformBuffer(command.worldMatrix);

		// 드로우 콜.
		context->DrawIndexed(command.mesh->GetIndexCount(), 0, 0);
	}

	void Renderer::EndScene(uint32_t vsync)
	{
		// 프론트-백 버퍼 교환.
		swapChain->Present(vsync, 0);
	}

	void Renderer::CreateDevices()
	{
		uint32_t flag = 0;

#if _DEBUG
		flag |= D3D11_CREATE_DEVICE_DEBUG;
#endif

		// 장치 생성 함수 호출.
		/*
		* _In_opt_ IDXGIAdapter* pAdapter,
		  D3D_DRIVER_TYPE DriverType,
		  HMODULE Software,
		  UINT Flags,
		  _In_reads_opt_( FeatureLevels ) CONST D3D_FEATURE_LEVEL*   pFeatureLevels,
		  UINT FeatureLevels,
		  UINT SDKVersion,
		  _COM_Outptr_opt_ ID3D11Device** ppDevice,
		  _Out_opt_ D3D_FEATURE_LEVEL* pFeatureLevel,
		  _COM_Outptr_opt_ ID3D11DeviceContext** ppImmediateContext
		*
		*/

		// 그래픽스 api 버전.
		D3D_FEATURE_LEVEL featureLevels[] =
		{
			D3D_FEATURE_LEVEL_11_1,
			D3D_FEATURE_LEVEL_11_0,
		};

		D3D_FEATURE_LEVEL selectedFeatureLevel = {};

		ThrowIfFailed(D3D11CreateDevice(
			nullptr,
			D3D_DRIVER_TYPE_HARDWARE,
			nullptr,
			flag,
			featureLevels,
			_countof(featureLevels),
			D3D11_SDK_VERSION,
			&device,
			nullptr, //&selectedFeatureLevel,
			&context
		), L"Failed to create device");
	}

	void Renderer::CreateSwapChain(const Win32Window& window)
	{
		// 스왑체인 생성을 위한 객체 생성.
		IDXGIFactory* factory = nullptr;

		//auto result = CreateDXGIFactory(
		//	__uuidof(IDXGIFactory),
		//	reinterpret_cast<void**>(&factory)
		//);

		auto result = CreateDXGIFactory(IID_PPV_ARGS(&factory));

		if (FAILED(result))
		{
			__debugbreak();
			// ...
			return;
		}

		/*
		* DXGI_MODE_DESC BufferDesc;
		  DXGI_SAMPLE_DESC SampleDesc;
		  DXGI_USAGE BufferUsage;
		  UINT BufferCount;
		  HWND OutputWindow;
		  BOOL Windowed;
		  DXGI_SWAP_EFFECT SwapEffect;
		  UINT Flags;
		*/

		DXGI_SWAP_CHAIN_DESC swapChainDesc = {};
		swapChainDesc.BufferDesc.Width = window.GetWidth();
		swapChainDesc.BufferDesc.Height = window.GetHeight();
		swapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		swapChainDesc.SampleDesc.Count = 1;
		swapChainDesc.SampleDesc.Quality = 0;
		swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		swapChainDesc.BufferCount = 2;
		swapChainDesc.OutputWindow = window.GetHandle();
		swapChainDesc.Windowed = true;		// 창모드 실행 여부.
		//swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
		swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

		// 스왑체인 생성.
		result = factory->CreateSwapChain(
			device,
			&swapChainDesc,
			&swapChain
		);

		if (FAILED(result))
		{
			__debugbreak();
			return;
		}

		// 해제.
		if (factory)
		{
			factory->Release();
			factory = nullptr;
		}
	}

	void Renderer::CreateRenderTargetView()
	{
		// 백버퍼(2차원 배열-텍스처) 정보 가져오기.
		ID3D11Texture2D* backbuffer = nullptr;
		ThrowIfFailed(
			swapChain->GetBuffer(0, IID_PPV_ARGS(&backbuffer)),
			L"Failed to get back buffer from swap chain");

		// 렌더 타겟 뷰 생성.
		ThrowIfFailed(device->CreateRenderTargetView(
			backbuffer, nullptr, &renderTargetView
		), L"Failed to create RTV");

		// 사용한 후 해제.
		SafeRelease(backbuffer);
	}

	void Renderer::CreateDepthStencilView(
		uint32_t width,
		uint32_t height)
	{
		// [데이터 (버퍼) - 뷰(View)] -> 바인딩.
		// 
		// 뎁스/스텐실 버퍼를 생성하기 위한 설명 구조체(Descriptor).
		/*
		* UINT Width;
		  UINT Height;
		  UINT MipLevels;
		  UINT ArraySize;
		  DXGI_FORMAT Format;
		  DXGI_SAMPLE_DESC SampleDesc;
		  D3D11_USAGE Usage;
		  UINT BindFlags;
		  UINT CPUAccessFlags;
		  UINT MiscFlags;
		*/
		D3D11_TEXTURE2D_DESC depthBufferDesc = {};
		depthBufferDesc.Width = width;
		depthBufferDesc.Height = height;
		depthBufferDesc.MipLevels = 1;
		depthBufferDesc.ArraySize = 1;
		depthBufferDesc.Format = DXGI_FORMAT_D24_UNORM_S8_UINT;
		depthBufferDesc.SampleDesc.Count = 1;	// 백버퍼와 동일해야함.
		depthBufferDesc.SampleDesc.Quality = 0;	// 백버퍼와 동일해야함.
		depthBufferDesc.Usage = D3D11_USAGE_DEFAULT;
		depthBufferDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;
		depthBufferDesc.CPUAccessFlags = 0;
		depthBufferDesc.MiscFlags = 0;

		ThrowIfFailed(device->CreateTexture2D(
			&depthBufferDesc,
			nullptr,
			&depthStencilBuffer),
			L"Failed to create depth stencil buffer");

		// 뎁스-스텐실 뷰 생성.
		D3D11_DEPTH_STENCIL_VIEW_DESC depthStencilViewDesc = {};
		depthStencilViewDesc.Format = depthBufferDesc.Format;
		depthStencilViewDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
		depthStencilViewDesc.Flags = 0;

		ThrowIfFailed(device->CreateDepthStencilView(
			depthStencilBuffer,
			&depthStencilViewDesc,
			&depthStencilView),
			L"Failed to create depth stencil view");
	}

	void Renderer::CreateViewport(uint32_t width, uint32_t height)
	{
		// 뷰포트 설정.
		viewport.TopLeftX = 0.0f;
		viewport.TopLeftY = 0.0f;
		viewport.Width = static_cast<float>(width);
		viewport.Height = static_cast<float>(height);
		viewport.MinDepth = 0.0f;
		viewport.MaxDepth = 1.0f;

		// 바인딩.
		context->RSSetViewports(1, &viewport);
	}

	void Renderer::CreateTransformBuffer()
	{
		// 버퍼 구성 정보.
		D3D11_BUFFER_DESC vertexBufferDesc = {};
		vertexBufferDesc.ByteWidth = sizeof(Matrix4);
		vertexBufferDesc.Usage = D3D11_USAGE_DYNAMIC;
		vertexBufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
		vertexBufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

		// 버퍼에 저장할 데이터.
		D3D11_SUBRESOURCE_DATA vertexBufferData = {};
		vertexBufferData.pSysMem = Matrix4::Identity.Data();

		ThrowIfFailed(device->CreateBuffer(
			&vertexBufferDesc,
			&vertexBufferData,
			&transformBuffer
		), L"Failed to create transform buffer");
	}

	void Renderer::UpdateTransformBuffer(const Matrix4& worldMatrix)
	{
		// 버퍼에 저장할 데이터 설정 과정 처리.
		// 아래 함수로 일반 버퍼의 데이터 변경 가능.
		// 간헐적인(너무 자주 아닌) 데이터 갱신 시 사용 권장.
		//context->UpdateSubresource()

		// 버퍼와 연결할 리소스 생성.
		D3D11_MAPPED_SUBRESOURCE mapped = {};

		// 버퍼와 연동.
		ThrowIfFailed(
			context->Map(transformBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped),
			L"Failed to map transform buffer");

		// 업데이트 할 데이터 설정.
		std::memcpy(mapped.pData, worldMatrix.Data(), sizeof(Matrix4));

		// 버퍼와 연동 해제.
		context->Unmap(transformBuffer, 0);
	}

	void Renderer::CreateCameraBuffer()
	{
		// 버퍼 구성 정보.
		D3D11_BUFFER_DESC bufferDesc = {};
		bufferDesc.ByteWidth = sizeof(CameraBufferData);
		bufferDesc.Usage = D3D11_USAGE_DYNAMIC;
		bufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
		bufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

		// 버퍼에 저장할 데이터.
		D3D11_SUBRESOURCE_DATA bufferData = {};
		bufferData.pSysMem = &cameraData;

		ThrowIfFailed(device->CreateBuffer(
			&bufferDesc,
			&bufferData,
			&cameraBuffer
		), L"Failed to create camera buffer");
	}

	void Renderer::UpdateCameraBuffer()
	{
		// 버퍼와 연결할 리소스 생성.
		D3D11_MAPPED_SUBRESOURCE mapped = {};

		// 버퍼와 연동.
		ThrowIfFailed(
			context->Map(cameraBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped),
			L"Failed to map camera buffer");

		// 업데이트 할 데이터 설정.
		//std::memcpy(mapped.pData, &cameraBuffer, sizeof(CameraBufferData));
		std::memcpy(mapped.pData, &cameraData, sizeof(CameraBufferData));

		// 버퍼와 연동 해제.
		context->Unmap(cameraBuffer, 0);
	}

	void Renderer::CreateLightBuffer()
	{
		// 버퍼 구성 정보.
		D3D11_BUFFER_DESC bufferDesc = {};
		bufferDesc.ByteWidth = sizeof(LightBufferData);
		bufferDesc.Usage = D3D11_USAGE_DYNAMIC;
		bufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
		bufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

		// 버퍼에 저장할 데이터.
		D3D11_SUBRESOURCE_DATA bufferData = {};
		bufferData.pSysMem = &lightData;

		ThrowIfFailed(device->CreateBuffer(
			&bufferDesc,
			&bufferData,
			&lightBuffer
		), L"Failed to create light buffer");
	}
	
	void Renderer::UpdateLightBuffer()
	{
		// 버퍼와 연결할 리소스 생성.
		D3D11_MAPPED_SUBRESOURCE mapped = {};

		// 버퍼와 연동.
		ThrowIfFailed(
			context->Map(lightBuffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped),
			L"Failed to map light buffer");

		// 업데이트 할 데이터 설정.
		std::memcpy(mapped.pData, &lightData, sizeof(LightBufferData));

		// 버퍼와 연동 해제.
		context->Unmap(lightBuffer, 0);
	}
}