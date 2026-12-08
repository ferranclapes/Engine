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

ComPtr<ID3D12Resource> ModuleResources::createTextureFromFile(const std::filesystem::path& path, bool defaultSRGB)
{
	const wchar_t* fileName = path.c_str();
	ScratchImage image;
	std::wstring ext = std::filesystem::path(path).extension();
	HRESULT hr;
	if (_wcsicmp(ext.c_str(), L".dds") == 0)
		hr = LoadFromDDSFile(fileName, DDS_FLAGS_NONE, nullptr,
			image);
	else if (_wcsicmp(ext.c_str(), L".tga") == 0)
		hr = LoadFromTGAFile(fileName, nullptr, image);
	else
		hr = LoadFromWICFile(fileName, WIC_FLAGS_NONE, nullptr,
			image);
	if (FAILED(hr)) return nullptr;

	const TexMetadata& metadata = image.GetMetadata();
	if (metadata.mipLevels == 1 && !IsCompressed(metadata.format))
	{
		ScratchImage mipChain;
		if (SUCCEEDED(GenerateMipMaps(image.GetImages(), image.GetImageCount(), image.GetMetadata(), TEX_FILTER_DEFAULT, 0, mipChain)))
			image = std::move(mipChain);
	}

	return createTextureFromImage(image, path.string().c_str());
}

ComPtr<ID3D12Resource> ModuleResources::createTextureFromImage(const ScratchImage& image, const char* name)
{
	ModuleD3D12* d3d12 = app->getD3D12();
	ID3D12Device* device = d3d12->getDevice();

	const TexMetadata metaData = image.GetMetadata();
	ComPtr<ID3D12Resource> texture;
	ComPtr<ID3D12Resource> upload;
	ID3D12Resource* texturePtr = nullptr;

	//Create the texture from the image
	bool ok = SUCCEEDED(CreateTexture(device, image.GetMetadata(), &texturePtr));
	if (ok)
	{
		texture = texturePtr;
		texturePtr->Release();
	}

	//Create upload buffer
	if (ok)
	{
		UINT64 size = GetRequiredIntermediateSize(texture.Get(), 0, UINT(image.GetImageCount()));
		upload = createUploadBuffer(size);
		ok = upload != nullptr;
	}

	//Prepare the data for the upload
	if (ok) 
	{
		std::vector<D3D12_SUBRESOURCE_DATA> subresourcesData;
		ok = SUCCEEDED(PrepareUpload(device, image.GetImages(), image.GetImageCount(), metaData, subresourcesData));
		
		ok = ok && UpdateSubresources(commandList.Get(), texture.Get(), upload.Get(), 0, 0, UINT(image.GetImageCount()), subresourcesData.data()) != 0;
	}

	if (ok)
	{
		CD3DX12_RESOURCE_BARRIER barrierToPixelShader = CD3DX12_RESOURCE_BARRIER::Transition(texture.Get(),D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
		commandList->ResourceBarrier(1, &barrierToPixelShader);
		commandList->Close();

		ID3D12CommandList* commandLists[] = { commandList.Get()};
		d3d12->getCommandQueue()->ExecuteCommandLists(UINT(std::size(commandLists)), commandLists);

		d3d12->flush();

		commandAllocator->Reset();
		ok = SUCCEEDED(commandList->Reset(commandAllocator.Get(), nullptr));

		texture->SetName(std::wstring(name, name + strlen(name)).c_str());
		return texture;
	}

	return ComPtr<ID3D12Resource>();
}
