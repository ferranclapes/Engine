#pragma once

#include "../Module.h"
#include "DebugDrawPass.h"
#include "../ImGuiPass.h"

#include "../ModuleSamplers.h"
#include "../FPSGraph.h"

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
	std::unique_ptr<ImGuiPass> gui;
	bool showGrid = true;
	bool showAxis = true;
	FPSGraph fpsGraph;

public:
	virtual bool init() override;
	virtual bool cleanUp() override;
	virtual void preRender() override;
	virtual void render() override;
	virtual void update() override;

private:
	void drawGUI(ID3D12GraphicsCommandList* commandList);

	bool createVertexBuffer();
	bool createRootSignature();
	bool createPSO();
};