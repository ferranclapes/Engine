#pragma once

#include "Module.h"

class ModuleResources : public Module
{
private:
	ComPtr<ID3D12GraphicsCommandList> commandList;
	ComPtr<ID3D12CommandAllocator> commandAllocator;

public:

	bool init() override;

	ComPtr<ID3D12Resource> createUploadBuffer(const void* data, size_t size, const char* name = nullptr);
	ComPtr<ID3D12Resource> createDefaultBuffer(const void* data, size_t size, const char* name = nullptr);

private:
	ComPtr<ID3D12Resource> createUploadBuffer(size_t size, const char* name = nullptr);
	ComPtr<ID3D12Resource> createDefaultBuffer(size_t size, D3D12_RESOURCE_FLAGS flags, const char* name = nullptr);

};