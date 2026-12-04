#pragma once

#include "Module.h"

#include <filesystem>
#include <vector>

namespace DirectX { class ScratchImage; }

class ModuleResources : public Module
{
private:
	ComPtr<ID3D12GraphicsCommandList> commandList;
	ComPtr<ID3D12CommandAllocator> commandAllocator;

public:

	bool init() override;

	ComPtr<ID3D12Resource> createUploadBuffer(const void* data, size_t size, const char* name = nullptr);
	ComPtr<ID3D12Resource> createDefaultBuffer(const void* data, size_t size, const char* name = nullptr);

	ComPtr<ID3D12Resource> createTextureFromFile(const std::filesystem::path& path, bool defaultSRGB = false);

private:
	ComPtr<ID3D12Resource> createUploadBuffer(size_t size, const char* name = nullptr);
	ComPtr<ID3D12Resource> createDefaultBuffer(size_t size, D3D12_RESOURCE_FLAGS flags, const char* name = nullptr);

	ComPtr<ID3D12Resource> createTextureFromImage(const ScratchImage& image, const char* name);
};