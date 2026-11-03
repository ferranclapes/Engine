#include "Globals.h"
#include "Exercise1.h"
#include "../ModuleD3D12.h"
#include "../Application.h"

void Exercise1::render() {
	ModuleD3D12* d3d12 = app->getD3D12();
	ID3D12GraphicsCommandList* commandList = d3d12->getCommandList();
}
