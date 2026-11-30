#pragma once
class ShaderTableDesc
{
	UINT handle = 0;
	UINT* refCount = nullptr;

public:
	ShaderTableDesc() = default;
	ShaderTableDesc(UINT handle, UINT* refCount) : handle(handle), refCount(refCount) { addRef(); }
	~ShaderTableDesc() { release(); }

	void CreateTextureSRV(ID3D12Resource* resource, UINT8 slot);

	void reset() { release(); }

private:
	void addRef();
	void release();
};

