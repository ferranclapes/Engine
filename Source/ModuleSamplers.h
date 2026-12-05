#pragma once

#include "Module.h"

class ModuleSamplers : public Module
{
public:
	enum Type
	{
		LINEAR_WRAP,
		POINT_WRAP,
		LINEAR_CLAMP,
		POINT_CLAMP,
		COUNT
	};
	static const char* getTypeName(Type type);
	static int getTypesCount() { return COUNT; }

	bool init() override;

	D3D12_CPU_DESCRIPTOR_HANDLE getCPUHandle(Type type) const
	{
		return CD3DX12_CPU_DESCRIPTOR_HANDLE(cpuStart, type, samplerDescriptorSize);
	}

	D3D12_GPU_DESCRIPTOR_HANDLE getGPUHandle(Type type) const
	{
		return CD3DX12_GPU_DESCRIPTOR_HANDLE(gpuStart, type, samplerDescriptorSize);
	}

	ID3D12DescriptorHeap* getHeap() { return samplerHeap.Get(); }

private:
	ComPtr<ID3D12DescriptorHeap> samplerHeap;
	UINT samplerDescriptorSize = 0;
	D3D12_CPU_DESCRIPTOR_HANDLE cpuStart = { 0 };
	D3D12_GPU_DESCRIPTOR_HANDLE gpuStart = { 0 };

	static const char* const typesNames[COUNT];

private:
	bool CreateDefaultSampler(ID3D12Device* device);
};

