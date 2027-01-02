#include "Globals.h"
#include "ModuleResources.h"
#include "Modules/ModuleD3D12.h"

ModuleResources::ModuleResources(ModuleD3D12& moduleD3D12) : moduleD3D12(moduleD3D12)
{
}

ComPtr<ID3D12Resource> ModuleResources::createUploadBuffer(const void* data, UINT64 size) {

	ComPtr<ID3D12Resource> resource;
	
	D3D12_HEAP_PROPERTIES properties = {};
	properties.Type = D3D12_HEAP_TYPE_UPLOAD;

	CD3DX12_RESOURCE_DESC buffer = CD3DX12_RESOURCE_DESC::Buffer(size);

	HRESULT hr = moduleD3D12.getDevice()->CreateCommittedResource(&properties, D3D12_HEAP_FLAG_NONE, &buffer, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&resource));
	if (FAILED(hr))
	{
		LOG("Error creating upload buffer: 0x%08X", hr);
		return nullptr;
	}

	// ...

	return resource;
}