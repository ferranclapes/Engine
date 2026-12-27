#pragma once

#include "Module.h"

class ModuleShaderDescriptors : public Module
{
public:
	bool init() override;

	ID3D12DescriptorHeap* getHeap() const { return heap.Get(); }

	UINT createSRV(ID3D12Resource* resource);
	D3D12_GPU_DESCRIPTOR_HANDLE getGPUHandle(UINT handle) const;
	D3D12_CPU_DESCRIPTOR_HANDLE getCPUHandle(UINT handle) const;


private:
	enum {MAX_DESCRIPTORS = 64};

	ComPtr<ID3D12DescriptorHeap> heap;
	UINT descriptorSize = 0;
	UINT nextFreeSlot = 0;
	
};

