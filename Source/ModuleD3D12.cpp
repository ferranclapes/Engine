#include "Globals.h"
#include "ModuleD3D12.h"
#include "ImGuiPass.h"


ModuleD3D12::ModuleD3D12(HWND hwnd_) : hwnd(hwnd_) {}
ModuleD3D12::~ModuleD3D12()
{
	if (fence && commandQueue)
	{
		const unsigned value = ++fenceValue;
		commandQueue->Signal(fence.Get(), value);
		if (fence->GetCompletedValue() < value)
		{
			fence->SetEventOnCompletion(value, event);
			WaitForSingleObject(event, INFINITE);
		}
	}

	delete gui;
	gui = nullptr;

	if (event)
	{
		CloseHandle(event);
		event = nullptr;
	}
}

bool ModuleD3D12::init() 
{
    // Enable the debug layer
#if (defined(_DEBUG))
    ComPtr<ID3D12Debug> debugInterface;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debugInterface))))
    {
        debugInterface->EnableDebugLayer();
    }
    else {
        LOG("D3D12 debug layer is unavailable");
    }
#endif

#if defined(_DEBUG)
	int factoryFlag = DXGI_CREATE_FACTORY_DEBUG;
#else
    int factoryFlag = 0;
#endif

	getWindowSize();

    if (FAILED(CreateDXGIFactory2(factoryFlag, IID_PPV_ARGS(&factory))))
    {
        LOG("Failed to create DXGIFactory");
        return false;
    }

	if (FAILED(factory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter))))
	{
		LOG("Failed to enumerate adapters");
		return false;
	}

	if (FAILED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&device))))
	{
		LOG("Failed to create D3D12 device");
		return false;
	}

	if (!createCommandAllocator())
	{
		LOG("Failed to create command allocator");
		return false;
	}

	if (!createCommandList())
	{
		LOG("Failed to create command list");
		return false;
	}

	if (!createCommandQueue())
	{
		LOG("Failed to create command queue");
		return false;
	}

	if (!createSwapChain())
	{
		LOG("Failed to create swap chain");
		return false;
	}

	if (!createRenderTargets())
	{
		LOG("Failed to create render targets");
		return false;
	}

	if (!createFence())
	{
		LOG("Failed to create fence");
		return false;
	}

	gui = new ImGuiPass(device.Get(), hwnd, {}, {});
	if (!createDepthBuffer())
	{
		LOG("Failed to create depth buffer");
		return false;
	}

#if defined(_DEBUG)
    ComPtr<ID3D12InfoQueue> infoQueue;
	device.As(&infoQueue);
    infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, TRUE);
    infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, TRUE);
    infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_WARNING, TRUE);
#endif

	event = CreateEvent(nullptr, FALSE, FALSE, nullptr);

	commandList->Close();

    return true;
}

void ModuleD3D12::flush() 
{
	commandQueue->Signal(fence.Get(), ++fenceValue);
	fence->SetEventOnCompletion(fenceValue, event);
	WaitForSingleObject(event, INFINITE);
}

void ModuleD3D12::preRender()
{
	currentBackBufferIndex = swapChain->GetCurrentBackBufferIndex();

	if (fenceValues[currentBackBufferIndex] != 0) 
	{
		fence->SetEventOnCompletion(fenceValues[currentBackBufferIndex], event);
		WaitForSingleObject(event, INFINITE);
	}

	gui->startFrame();

	commandAllocators[currentBackBufferIndex]->Reset();
}

void ModuleD3D12::resize(unsigned new_width, unsigned new_height)
{
	if (new_width == 0 || new_height == 0) return;

	const unsigned value = ++fenceValue;
	commandQueue->Signal(fence.Get(), value);
	if (fence->GetCompletedValue() < value) 
	{
		fence->SetEventOnCompletion(value, event);
		WaitForSingleObject(event, INFINITE);
	}

	for (UINT i = 0; i < FRAMES_IN_FLIGHT; ++i) {
		backBuffers[i].Reset();
	}

	windowHeight = new_height;
	windowWidth = new_width;

	swapChain.Get()->ResizeBuffers(FRAMES_IN_FLIGHT, new_width, new_height, DXGI_FORMAT_R8G8B8A8_UNORM, 0);

	createRenderTargets();
	createDepthBuffer();

}

void ModuleD3D12::present() 
{
	swapChain->Present(1, 0);
}

void ModuleD3D12::postRender()
{
	commandQueue->Signal(fence.Get(), ++fenceValue);
	fenceValues[currentBackBufferIndex] = fenceValue;
}

bool ModuleD3D12::createCommandAllocator() {
	bool ok = true;
	for (unsigned i = 0; ok && i < FRAMES_IN_FLIGHT; ++i) {
		ok = SUCCEEDED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocators[i])));
	}

	return ok;
}

bool ModuleD3D12::createCommandList() {

	UINT nodeMask = 0; // Set to 0 for single GPU operation
	D3D12_COMMAND_LIST_TYPE type = D3D12_COMMAND_LIST_TYPE_DIRECT;

	return SUCCEEDED(device->CreateCommandList(nodeMask, type, commandAllocators[0].Get(), nullptr, IID_PPV_ARGS(&commandList)));
}

bool ModuleD3D12::createCommandQueue() {
	D3D12_COMMAND_QUEUE_DESC queueDesc = {};
	queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    queueDesc.Priority = D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
    queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;

    return SUCCEEDED(device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&commandQueue)));
}

bool ModuleD3D12::createRenderTargets() {
	D3D12_DESCRIPTOR_HEAP_DESC desc = {};
	desc.NumDescriptors = FRAMES_IN_FLIGHT;
	desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
	
	if (FAILED(device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&rtvHeap)))) {
		return false;
	}

	D3D12_CPU_DESCRIPTOR_HANDLE rtvHandle = rtvHeap->GetCPUDescriptorHandleForHeapStart();
	UINT rtvDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

	for (UINT i = 0; i < FRAMES_IN_FLIGHT; ++i) {
		if (FAILED(swapChain->GetBuffer(i, IID_PPV_ARGS(&backBuffers[i])))) {
			return false;
		}
		backBuffers[i]->SetName(L"BackBuffer");
		device->CreateRenderTargetView(backBuffers[i].Get(), nullptr, rtvHandle);
		rtvHandle.ptr += rtvDescriptorSize;
	}
	return true;
}

bool ModuleD3D12::createDepthBuffer() {
	D3D12_HEAP_PROPERTIES heapProp = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
	D3D12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Tex2D(DXGI_FORMAT_D32_FLOAT, windowWidth, windowHeight, 1, 1, 1, 0, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL);
	D3D12_CLEAR_VALUE clearValue = {};
	clearValue.Format = DXGI_FORMAT_D32_FLOAT;
	clearValue.DepthStencil.Depth = 1.0f;
	clearValue.DepthStencil.Stencil = 0;

	bool ok = SUCCEEDED(device->CreateCommittedResource(&heapProp, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_DEPTH_WRITE, &clearValue, IID_PPV_ARGS(&depthBuffer)));

	if (ok) {
		depthBuffer->SetName(L"DepthBuffer Texture");

		D3D12_DESCRIPTOR_HEAP_DESC dsvHeapDesc = {};
		dsvHeapDesc.NumDescriptors = 1;
		dsvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
		dsvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
		ok = SUCCEEDED(device->CreateDescriptorHeap(&dsvHeapDesc, IID_PPV_ARGS(&depthDescriptorHeap)));
	}

	if (ok) {
		device->CreateDepthStencilView(depthBuffer.Get(), nullptr, depthDescriptorHeap->GetCPUDescriptorHandleForHeapStart());
	}

	return ok;
}

bool ModuleD3D12::createSwapChain() {
	DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};

	swapChainDesc.Width = windowWidth;
	swapChainDesc.Height = windowHeight;
	swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	swapChainDesc.Stereo = FALSE;
	swapChainDesc.SampleDesc = { 1, 0 };
	swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	swapChainDesc.BufferCount = FRAMES_IN_FLIGHT;
	swapChainDesc.Scaling = DXGI_SCALING_STRETCH;
	swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED;
	swapChainDesc.Flags = 0;

	ComPtr<IDXGISwapChain1> swapChain1;

	if (FAILED(factory->CreateSwapChainForHwnd(commandQueue.Get(), hwnd, &swapChainDesc, nullptr, nullptr, &swapChain1))) {
		return false;
	}

	return SUCCEEDED(swapChain1.As(&swapChain));
}

bool ModuleD3D12::createFence() {
	return SUCCEEDED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)));
}

void ModuleD3D12::getWindowSize() {
	RECT clientRect;
	GetClientRect(hwnd, &clientRect);
	windowWidth = clientRect.right - clientRect.left;
	windowHeight = clientRect.bottom - clientRect.top;
}

D3D12_CPU_DESCRIPTOR_HANDLE ModuleD3D12::getCurrentBackBufferRTV() {
	return CD3DX12_CPU_DESCRIPTOR_HANDLE(rtvHeap->GetCPUDescriptorHandleForHeapStart(), currentBackBufferIndex * device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV));
}

D3D12_CPU_DESCRIPTOR_HANDLE ModuleD3D12::getDepthBufferDescriptor() {
	return depthDescriptorHeap->GetCPUDescriptorHandleForHeapStart();
}