#pragma once

#include "Globals.h"
#include "Module.h"

class ModuleD3D12;

class ModuleResources : public Module
{
public:

	ModuleResources(ModuleD3D12& moduleD3D12);

	~ModuleResources() {};

	ComPtr<ID3D12Resource> createUploadBuffer(const void* data, UINT64 size);

private:

	ModuleD3D12& moduleD3D12;

};