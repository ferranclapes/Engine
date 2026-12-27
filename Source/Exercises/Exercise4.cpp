#include "Globals.h"
#include "Exercise4.h"

#include "../ModuleD3D12.h"
#include "../ImGuiPass.h"
#include "../ModuleResources.h"
#include "../ModuleShaderDescriptors.h"
#include "../Application.h"
#include "../ReadData.h"
#include "../ModuleCamera.h"

bool Exercise4::init() {
	bool ok = createVertexBuffer();
	ok = ok && createRootSignature();
	ok = ok && createPSO();

	// New for Exercise 4
	if (ok) 
	{
		dogTexture = app->getResources()->createTextureFromFile(L"Assets/dog.dds", "Exercise4");
		if (!dogTexture) {
			LOG("Failed to load the texture.")
		}
		dogSRVindex = app->getShaderDescriptors()->createSRV(dogTexture.Get());
	}
	//===================

	if (ok)
	{
		ModuleD3D12* d3d12 = app->getD3D12();
		debugDrawPass = std::make_unique<DebugDrawPass>(d3d12->getDevice(), d3d12->getCommandQueue());
		gui = std::make_unique<ImGuiPass>(d3d12->getDevice(), d3d12->getHWND());
	}

	return ok;
}

bool Exercise4::cleanUp() {
	debugDrawPass.reset();
	gui.reset();
	return true;
}

void Exercise4::update() {
	fpsGraph.update();
}

void Exercise4::preRender() {
	gui->startFrame();
}

void Exercise4::render() {
	ModuleD3D12* d3d12 = app->getD3D12();
	ID3D12Device* device = d3d12->getDevice();
	ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();
	ID3D12CommandAllocator* commandAllocator = d3d12->getCommandAllocator();
	ID3D12Resource* backBuffer = d3d12->getCurrentBackBuffer();
	ModuleSamplers* samplers = app->getSamplers();
	auto rtvHandle = d3d12->getCurrentBackBufferRTV();
	unsigned windowWidth = d3d12->getWindowWidth();
	unsigned windowHeight = d3d12->getWindowHeight();

	D3D12_VIEWPORT viewport{ 0.0, 0.0, float(windowWidth), float(windowHeight) , 0.0, 1.0 };
	D3D12_RECT scissor{ 0, 0, windowWidth, windowHeight };
	CD3DX12_RESOURCE_BARRIER barrierToRender = CD3DX12_RESOURCE_BARRIER::Transition(backBuffer, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
	CD3DX12_RESOURCE_BARRIER barrierToPresent = CD3DX12_RESOURCE_BARRIER::Transition(backBuffer, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);


	commandList->Reset(commandAllocator, pso.Get());

	commandList->ResourceBarrier(1, &barrierToRender);


	Matrix model = Matrix::Identity;
	Matrix view = app->getCamera()->getViewMatrix();
	Matrix projection = app->getCamera()->getProjectionMatrix()	;
	Matrix mvp = (model * view * projection).Transpose();

	D3D12_CPU_DESCRIPTOR_HANDLE dsv = d3d12->getDepthBufferDescriptor();

	commandList->OMSetRenderTargets(1, &rtvHandle, false, &dsv);
	float clearColor[] = { 0.2f, 0.2f, 0.2f, 1.0f };
	commandList->ClearRenderTargetView(rtvHandle, clearColor, 0, nullptr);
	commandList->ClearDepthStencilView(dsv, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, nullptr);

	commandList->SetGraphicsRootSignature(rootSignature.Get());

	commandList->IASetVertexBuffers(0, 1, &vertexBufferView);

	commandList->RSSetViewports(1, &viewport);
	commandList->RSSetScissorRects(1, &scissor);

	commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

	commandList->SetGraphicsRoot32BitConstants(0, sizeof(Matrix) / sizeof(UINT32), &mvp, 0);

	// New for Exercise 4
	ID3D12DescriptorHeap* heaps[] = { app->getShaderDescriptors()->getHeap(), samplers->getHeap()};
	commandList->SetDescriptorHeaps(2, heaps);

	commandList->SetGraphicsRootDescriptorTable(1, app->getShaderDescriptors()->getGPUHandle(dogSRVindex));
	commandList->SetGraphicsRootDescriptorTable(2, app->getSamplers()->getGPUHandle(ModuleSamplers::Type(sampler)));
	//===================

	commandList->DrawInstanced(6, 1, 0, 0);

	if (showGrid) dd::xzSquareGrid(-100.0f, 100.0f, 0.0f, 1.0f, dd::colors::LightGray);
	if (showAxis) dd::axisTriad(ddConvert(Matrix::Identity), 0.1f, 2.0f);

	debugDrawPass->record(commandList, windowWidth, windowHeight, view, projection);

	drawGUI(commandList);

	commandList->ResourceBarrier(1, &barrierToPresent);

	commandList->Close();
	ID3D12CommandList* commandLists[] = { commandList };
	d3d12->getCommandQueue()->ExecuteCommandLists(UINT(std::size(commandLists)), commandLists);

	d3d12->present();
}

void Exercise4::drawGUI(ID3D12GraphicsCommandList* commandList)
{
	if (ImGui::Begin("Editor window"))
	{
		fpsGraph.draw(false);

		if (ImGui::CollapsingHeader("Debug Draw Options"))
		{
			ImGui::Checkbox("Grid", &showGrid);
			ImGui::SameLine();
			ImGui::Checkbox("Axis", &showAxis);
		}

		if (ImGui::CollapsingHeader("Sampler Options"))
		{
			ImGui::Text("Sampler");
			ImGui::SameLine();
			if (ImGui::BeginCombo("##sampler", ModuleSamplers::getTypeName(ModuleSamplers::Type(sampler))))
			{
				for (int i = 0; i < int(ModuleSamplers::getTypesCount()); ++i)
				{
					bool isSelected = (sampler == i);
					if (ImGui::Selectable(ModuleSamplers::getTypeName(ModuleSamplers::Type(i)), isSelected))
						sampler = i;
					if (isSelected)
						ImGui::SetItemDefaultFocus();
				}
				ImGui::EndCombo();
			}
		}

		if (ImGui::CollapsingHeader("Camera Options"))
		{
			ModuleCamera* camera = app->getCamera();
			float fov = XMConvertToDegrees(camera->getFOV());
			ImGui::SliderFloat("FOV", &fov, 1.0f, 179.0f);
			camera->setFOV(XMConvertToRadians(fov));

			float nearPlane = camera->getNearPlane();
			ImGui::SliderFloat("Near Plane", &nearPlane, 0.1f, 100.0f);
			float farPlane = camera->getFarPlane();
			ImGui::SliderFloat("Far Plane", &farPlane, 0.1f, 1000.0f);
			camera->setPlaneDistances(nearPlane, farPlane);

			float cameraSpeed = camera->getCameraSpeed();
			ImGui::SliderFloat("Camera Speed", &cameraSpeed, 0.1f, 100.0f);
			camera->setCameraSpeed(cameraSpeed);
		}
	}
	ImGui::End();
	gui->record(commandList);
}

bool Exercise4::createVertexBuffer() {

	struct Vertex
	{
		Vector3 position;
		Vector2 uv;
	};

	Vertex vertices[] =
	{
		{ Vector3(-1.0f, -1.0f, 0.0f), Vector2(-0.2f, 1.2f) },
		{ Vector3( -1.0f, 1.0f, 0.0f), Vector2(-0.2f, -0.2f) },
		{ Vector3(1.0f, 1.0f, 0.0f), Vector2(1.2f, -0.2f) },
		{ Vector3(-1.0f, -1.0f, 0.0f), Vector2(-0.2f, 1.2f)  },
		{ Vector3(1.0f, 1.0f, 0.0f), Vector2(1.2f, -0.2f) },
		{ Vector3(1.0f, -1.0f, 0.0f), Vector2(1.2f, 1.2f) }
	};

	vertexBuffer = app->getResources()->createDefaultBuffer(vertices, sizeof(vertices), "Exercise4");

	vertexBufferView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
	vertexBufferView.StrideInBytes = sizeof(Vertex);
	vertexBufferView.SizeInBytes = sizeof(vertices);

	return true;
}

bool Exercise4::createRootSignature()
{
	CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc = {};

	// New for Exercise 4
	CD3DX12_ROOT_PARAMETER rootParameters[3] = {};
	CD3DX12_DESCRIPTOR_RANGE srvRange, samplerRange;
	srvRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0);
	samplerRange.Init(D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER, 1, 0);

	rootParameters[0].InitAsConstants(sizeof(Matrix) / sizeof(UINT32), 0, 0, D3D12_SHADER_VISIBILITY_VERTEX);
	rootParameters[1].InitAsDescriptorTable(1, &srvRange, D3D12_SHADER_VISIBILITY_PIXEL);
	rootParameters[2].InitAsDescriptorTable(1, &samplerRange, D3D12_SHADER_VISIBILITY_PIXEL);


	/* STATIC SAMPLER
	CD3DX12_STATIC_SAMPLER_DESC linearWrapSampler;
	linearWrapSampler.Init(0,
		D3D12_FILTER_MIN_MAG_MIP_LINEAR,
		D3D12_TEXTURE_ADDRESS_MODE_WRAP,
		D3D12_TEXTURE_ADDRESS_MODE_WRAP,
		D3D12_TEXTURE_ADDRESS_MODE_WRAP);

	rootSignatureDesc.Init(2, rootParameters, 1, &linearWrapSampler, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT)
	*/

	rootSignatureDesc.Init(3, rootParameters, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);
	//===================


	ComPtr<ID3DBlob> blob;
	if (FAILED(D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr)))
	{
		return false;
	}

	if (FAILED(app->getD3D12()->getDevice()->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&rootSignature))))
	{
		return false;
	}

	return true;
}

bool Exercise4::createPSO() {

	auto dataVS = DX::ReadData(L"Exercise4VS.cso");
	auto dataPS = DX::ReadData(L"Exercise4PS.cso");

	D3D12_INPUT_ELEMENT_DESC inputLayout[] = { 
		{ "MY_POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT, D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }
	};

	D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};

	psoDesc.pRootSignature = rootSignature.Get();
	psoDesc.VS = { dataVS.data(), dataVS.size() };
	psoDesc.PS = { dataPS.data(), dataPS.size() };
	psoDesc.InputLayout = { inputLayout, sizeof(inputLayout) / sizeof(D3D12_INPUT_ELEMENT_DESC) };
	psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
	psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
	psoDesc.NumRenderTargets = 1;
	psoDesc.SampleDesc = { 1, 0 };
	psoDesc.SampleMask = 0xffffffff;
	psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
	psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
	psoDesc.DSVFormat = DXGI_FORMAT_D32_FLOAT;
	psoDesc.DepthStencilState = CD3DX12_DEPTH_STENCIL_DESC(D3D12_DEFAULT);

	bool ok = SUCCEEDED(app->getD3D12()->getDevice()->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&pso)));

	return ok;
}