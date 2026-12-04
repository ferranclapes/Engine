#pragma once

#include "Module.h"
#include <dxgi1_6.h>

class ImGuiPass;

class ModuleD3D12 : public Module
{
public:
	ModuleD3D12(HWND hwnd_);
	~ModuleD3D12() override;

	bool init() override;
	void flush();

	void resize(unsigned new_width, unsigned new_height) override;

	void preRender() override;
	void render() override {};
	void present();
	void postRender() override;

	unsigned getWindowWidth() { return windowWidth; }
	unsigned getWindowHeight() { return windowHeight; }

	ID3D12Device5* getDevice() { return device.Get(); }
	ID3D12GraphicsCommandList* getCommandList() { return commandList.Get(); }
	ID3D12CommandAllocator* getCommandAllocator() { return commandAllocators[currentBackBufferIndex].Get(); }
	ID3D12CommandQueue* getCommandQueue() { return commandQueue.Get(); }
	ID3D12Resource* getCurrentBackBuffer() { return backBuffers[currentBackBufferIndex].Get(); }

	D3D12_CPU_DESCRIPTOR_HANDLE getCurrentBackBufferRTV();
	D3D12_CPU_DESCRIPTOR_HANDLE getDepthBufferDescriptor();

	ImGuiPass* getGui() { return gui; }

private:
	HWND hwnd;
	unsigned windowWidth;
	unsigned windowHeight;

	ComPtr<IDXGIFactory6> factory;
	ComPtr<IDXGIAdapter> adapter;
	ComPtr<ID3D12Device5> device;

	HANDLE event;
	ComPtr<ID3D12Fence> fence;
	unsigned fenceValues[FRAMES_IN_FLIGHT] = {0, 0, 0};
	unsigned fenceValue = 0;

	ComPtr<ID3D12CommandAllocator> commandAllocators[FRAMES_IN_FLIGHT];
	ComPtr<ID3D12GraphicsCommandList> commandList;
	ComPtr<ID3D12CommandQueue> commandQueue;

	ComPtr<ID3D12DescriptorHeap> rtvHeap;
	ComPtr<ID3D12Resource> backBuffers[FRAMES_IN_FLIGHT];
	ComPtr<ID3D12Resource> depthBuffer;
	ComPtr<ID3D12DescriptorHeap> depthDescriptorHeap;

	ComPtr<IDXGISwapChain4> swapChain;

	unsigned currentBackBufferIndex = 0;

	ImGuiPass* gui;


private:
	bool createCommandAllocator();
	bool createCommandList();
	bool createCommandQueue();

	bool createRenderTargets();
	bool createDepthBuffer();

	bool createSwapChain();
	bool createFence();

	void getWindowSize();
};