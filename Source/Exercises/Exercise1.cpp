#include "Globals.h"
#include "Exercise1.h"
#include "ImGuiPass.h"

#include "../ModuleD3D12.h"
#include "../Application.h"

bool Exercise1::init() {
	ModuleD3D12* d3d12 = app->getD3D12();
	gui = std::make_unique<ImGuiPass>(d3d12->getDevice(), d3d12->getHWND());
	return true;
}

void Exercise1::render() {
	ModuleD3D12* d3d12 = app->getD3D12();
	ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();
	ID3D12Resource* backBuffer = d3d12->getCurrentBackBuffer();
	auto backBufferHandel = d3d12->getCurrentBackBufferRTV();

	commandList->Reset(d3d12->getCommandAllocator(), nullptr);


	CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(backBuffer, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
	commandList->ResourceBarrier(1, &barrier);

	float clearColor[] = { 1.0f, 0.0f, 0.0f, 1.0f };
	commandList->ClearRenderTargetView(d3d12->getCurrentBackBufferRTV(), clearColor, 0, nullptr);

	commandList->OMSetRenderTargets(1, &backBufferHandel, false, nullptr);

	ImGui::ShowDemoWindow();
	gui->record(commandList);

	barrier = CD3DX12_RESOURCE_BARRIER::Transition(backBuffer, D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
	commandList->ResourceBarrier(1, &barrier);

	commandList->Close();
	ID3D12CommandList* commandLists[] = { commandList };
	d3d12->getCommandQueue()->ExecuteCommandLists(UINT(std::size(commandLists)), commandLists);

	d3d12->present();
}
