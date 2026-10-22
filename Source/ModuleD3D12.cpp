#include "Globals.h"
#include "ModuleD3D12.h"

bool ModuleD3D12::init() {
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

    #if defined(_DEBUG)
        ComPtr<ID3D12InfoQueue> infoQueue;
	    device.As(&infoQueue);
        infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_CORRUPTION, TRUE);
        infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_ERROR, TRUE);
        infoQueue->SetBreakOnSeverity(D3D12_MESSAGE_SEVERITY_WARNING, TRUE);
    #endif

    return true;
}