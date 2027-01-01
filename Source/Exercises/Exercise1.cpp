#include "Globals.h"
#include "Exercise1.h"
#include "Modules/ModuleD3D12.h"

Exercise1::Exercise1(ModuleD3D12& moduleD3D12) : moduleD3D12(moduleD3D12)
{
}


void Exercise1::render()
{
	FLOAT const colour[] = {1.0f, 0.0f, 0.5f, 1.0f};
	moduleD3D12.getCommandList()->ClearRenderTargetView(moduleD3D12.getCurrentRtvHandle(), colour, 0, nullptr);
}