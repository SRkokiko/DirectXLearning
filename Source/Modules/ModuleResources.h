#pragma once

#include "Globals.h"
#include "Module.h"

class ModuleD3D12;

class ModuleResources : public Module
{
public:

	ModuleResources(ModuleD3D12& moduleD3D12);

	~ModuleResources() {};

	bool init() override;

	ComPtr<ID3D12Resource> createUploadBuffer(const void* data, UINT64 size);

	ComPtr<ID3D12Resource> createDefaultBuffer(const void* data, UINT64 size);

private:
	bool createCommandAllocator();
	bool createCommandList();

private:

	ModuleD3D12& moduleD3D12;

	ComPtr<ID3D12CommandAllocator> commandAllocator;
	ComPtr<ID3D12GraphicsCommandList> commandList;

};