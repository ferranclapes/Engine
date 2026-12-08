#pragma once

#include "../Module.h"
#include "DebugDrawPass.h"

#include "../ModuleSamplers.h"
#include "../FPSGraph.h"

class ImGuiPass;

class Exercise4 : public Module
{
private:
	ComPtr<ID3D12Resource> vertexBuffer;
	D3D12_VERTEX_BUFFER_VIEW vertexBufferView;
	ComPtr<ID3D12RootSignature> rootSignature;
	ComPtr<ID3D12PipelineState> pso;
	std::unique_ptr<DebugDrawPass> debugDrawPass;

	ComPtr<ID3D12Resource> dogTexture;
	UINT dogSRVindex;

	int sampler = int(ModuleSamplers::LINEAR_WRAP);

	//GUI
	bool showGrid = true;
	bool showAxis = true;
	FPSGraph fpsGraph;

public:
	virtual bool init() override;
	virtual void render() override;
	virtual void update() override;

private:
	void drawGUI(ImGuiPass* gui, ID3D12GraphicsCommandList* commandList);

	bool createVertexBuffer();
	bool createRootSignature();
	bool createPSO();
};