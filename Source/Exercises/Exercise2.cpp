#include "Globals.h"
#include "Exercise2.h"
#include "Modules/ModuleD3D12.h"
#include "Modules/ModuleResources.h"

Exercise2::Exercise2(ModuleD3D12& moduleD3D12, ModuleResources& moduleResources) : moduleD3D12(moduleD3D12), moduleResources(moduleResources)
{
}

bool Exercise2::init()
{
	Vertex vertexArray[3] = {};
	vertexArray[0] = { -1.0f, -1.0f, 0.0f };
	vertexArray[1] = { 0.0f, 1.0f, 0.0f };
	vertexArray[2] = { 1.0f, -1.0f, 0.0f };

	buffer = moduleResources.createDefaultBuffer(vertexArray, sizeof(vertexArray));

	if (!buffer)
		return false;

	bufferView.BufferLocation = buffer->GetGPUVirtualAddress();
	bufferView.SizeInBytes = static_cast<UINT>(sizeof(vertexArray));
	bufferView.StrideInBytes = static_cast <UINT>(sizeof(Vertex));

	return true; 
}

void Exercise2::render()
{
}