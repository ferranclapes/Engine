#pragma once

#include "Module.h"
#include <dxgi1_6.h>

class ModuleD3D12 : public Module
{
public:
	ModuleD3D12(HWND hwnd) : hwnd(hwnd) {}
	bool init() override;

	void preRender() override;
	void render() override;
	void postRender() override;

	ID3D12GraphicsCommandList* getCommandList() { return commandList.Get(); }

private:
	HWND hwnd;
	unsigned windowWidth;
	unsigned windowHeight;

	ComPtr<IDXGIFactory6> factory;
	ComPtr<IDXGIAdapter> adapter;
	ComPtr<ID3D12Device5> device;

	int frameCounter = 0;
	HANDLE event;
	ComPtr<ID3D12Fence> fence;

	ComPtr<ID3D12CommandAllocator> commandAllocator;
	ComPtr<ID3D12GraphicsCommandList> commandList;
	ComPtr<ID3D12CommandQueue> commandQueue;

	ComPtr<IDXGISwapChain4> swapChain;


private:
	bool createCommandAllocator();
	bool createCommandList();
	bool createCommandQueue();

	bool createSwapChain();
	bool createFence();

	void getWindowSize();
};