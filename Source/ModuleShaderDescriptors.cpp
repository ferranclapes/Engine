#include "Globals.h"
#include "ModuleShaderDescriptors.h"

#include "Application.h"
#include "ModuleD3D12.h"

bool ModuleShaderDescriptors::init()
{
	ModuleD3D12* d3d12 = app->getD3D12();
	ID3D12Device* device = d3d12->getDevice();

	D3D12_DESCRIPTOR_HEAP_DESC heapDesc = {};
	heapDesc.NumDescriptors = MAX_DESCRIPTORS;
	heapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
	heapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;

	device->CreateDescriptorHeap(&heapDesc, IID_PPV_ARGS(&heap));

	heap->SetName(L"Shader Descriptor Heap");

	descriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

	return true;
}

UINT ModuleShaderDescriptors::createSRV(ID3D12Resource* resource)
{
	_ASSERTE(nextFreeSlot < MAX_DESCRIPTORS);
	_ASSERTE(resource != nullptr);

	UINT index = nextFreeSlot++;
	app->getD3D12()->getDevice()->CreateShaderResourceView(resource, nullptr, getCPUHandle(index));
	return index;
}

D3D12_CPU_DESCRIPTOR_HANDLE ModuleShaderDescriptors::getCPUHandle(UINT index) const
{
	_ASSERT(index < nextFreeSlot);
	D3D12_CPU_DESCRIPTOR_HANDLE handle = heap->GetCPUDescriptorHandleForHeapStart();
	handle.ptr += index * descriptorSize;
	return handle;
}

D3D12_GPU_DESCRIPTOR_HANDLE ModuleShaderDescriptors::getGPUHandle(UINT index) const
{
	_ASSERT(index < nextFreeSlot);
	D3D12_GPU_DESCRIPTOR_HANDLE handle = heap->GetGPUDescriptorHandleForHeapStart();
	handle.ptr += index * descriptorSize;
	return handle;
}