#include "Globals.h"

#include "ModuleResources.h"

#include "Application.h"
#include "ModuleD3D12.h"

#include "DirectXTex.h"

bool ModuleResources::init() 
{
	ModuleD3D12* d3d12 = app->getD3D12();
	ID3D12Device4* device = d3d12->getDevice();

	bool ok = SUCCEEDED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator)));
	ok = ok && SUCCEEDED(device->CreateCommandList1(0, D3D12_COMMAND_LIST_TYPE_DIRECT, D3D12_COMMAND_LIST_FLAG_NONE, IID_PPV_ARGS(&commandList)));
	ok = ok && SUCCEEDED(commandList->Reset(commandAllocator.Get(), nullptr));

	return ok;
}

ComPtr<ID3D12Resource> ModuleResources::createUploadBuffer(size_t size, const char* name)
{
	ModuleD3D12* d3d12 = app->getD3D12();
	ID3D12Device* device = d3d12->getDevice();
	ID3D12CommandQueue* commandQueue = d3d12->getCommandQueue();

	ComPtr<ID3D12Resource1> uploadBuffer;

	CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_UPLOAD);
	CD3DX12_RESOURCE_DESC bufferDesc = CD3DX12_RESOURCE_DESC::Buffer(size);
	device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &bufferDesc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&uploadBuffer));

	if (name) {
		std::wstring convertStr(name, name + strlen(name));
		uploadBuffer->SetName(convertStr.c_str());
	}

	return uploadBuffer;
}

ComPtr<ID3D12Resource> ModuleResources::createUploadBuffer(const void* data, size_t size, const char* name)
{
	ComPtr<ID3D12Resource> uploadBuffer = createUploadBuffer(size, name);

	BYTE* pData = nullptr;
	CD3DX12_RANGE readRange(0, 0);
	uploadBuffer->Map(0, &readRange, reinterpret_cast<void**>(&pData));
	memcpy(pData, data, size);
	uploadBuffer->Unmap(0, nullptr);

	return uploadBuffer;
}

ComPtr<ID3D12Resource> ModuleResources::createDefaultBuffer(size_t size, D3D12_RESOURCE_FLAGS flags, const char* name)
{
	ID3D12Device* device = app->getD3D12()->getDevice();

	ComPtr<ID3D12Resource> defaultBuffer;

	CD3DX12_HEAP_PROPERTIES heapProps = CD3DX12_HEAP_PROPERTIES(D3D12_HEAP_TYPE_DEFAULT);
	CD3DX12_RESOURCE_DESC heapDesc = CD3DX12_RESOURCE_DESC::Buffer(size, flags);
	device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &heapDesc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&defaultBuffer));

	if (name)
	{
		std::wstring convertStr(name, name + strlen(name));
		defaultBuffer->SetName(convertStr.c_str());
	}

	return defaultBuffer;
}

ComPtr<ID3D12Resource> ModuleResources::createDefaultBuffer(const void* data, size_t size, const char* name)
{
	ComPtr<ID3D12Resource> defaultBuffer = createDefaultBuffer(size, D3D12_RESOURCE_FLAG_NONE, name);
	ComPtr<ID3D12Resource> uploadBuffer = createUploadBuffer(size, name);

	ModuleD3D12* d3d12 = app->getD3D12();
	ID3D12CommandQueue* commandQueue = d3d12->getCommandQueue();

	BYTE* pData = nullptr;
	CD3DX12_RANGE readRange(0, 0);
	uploadBuffer->Map(0, &readRange, reinterpret_cast<void**>(&pData));
	memcpy(pData, data, size);
	uploadBuffer->Unmap(0, nullptr);

	commandList->CopyBufferRegion(defaultBuffer.Get(), 0, uploadBuffer.Get(), 0, size);
	commandList->Close();

	ID3D12CommandList* commandLists[] = { commandList.Get() };

	commandQueue->ExecuteCommandLists(UINT(std::size(commandLists)), commandLists);

	d3d12->flush();

	commandAllocator->Reset();
	commandList->Reset(commandAllocator.Get(), nullptr);

	return defaultBuffer;
}