#pragma once

#include "Module.h"
#include <dxgi1_6.h>

class ModuleD3D12 : public Module
{
public:
	bool init() override;

private:
	ComPtr<IDXGIFactory6> factory;
	ComPtr<IDXGIAdapter> adapter;
	ComPtr<ID3D12Device5> device;

};