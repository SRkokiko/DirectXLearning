#include "Globals.h"
#include "ModuleResources.h"
#include "Modules/ModuleD3D12.h"

ModuleResources::ModuleResources(ModuleD3D12& moduleD3D12) : moduleD3D12(moduleD3D12)
{
}

bool ModuleResources::init()
{
	return createCommandAllocator() && createCommandList();
}

ComPtr<ID3D12Resource> ModuleResources::createUploadBuffer(const void* data, UINT64 size) {

	ComPtr<ID3D12Resource> buffer;
	
	D3D12_HEAP_PROPERTIES properties = {};
	properties.Type = D3D12_HEAP_TYPE_UPLOAD;

	CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size);

	HRESULT hr = moduleD3D12.getDevice()->CreateCommittedResource(&properties, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&buffer));
	if (FAILED(hr))
	{
		LOG("Error creating upload buffer: 0x%08X", hr);
		return nullptr;
	}

	void* bufferData = nullptr;
	D3D12_RANGE range = { 0,0 };
	hr = buffer->Map(0, &range, &bufferData);
	if (FAILED(hr))
	{
		LOG("Error mapping upload buffer: 0x%08X", hr);
		return nullptr;
	}

	memcpy(bufferData, data, size);

	buffer->Unmap(0, nullptr);

	return buffer;
}

ComPtr<ID3D12Resource> ModuleResources::createDefaultBuffer(const void* data, UINT64 size) {

	ComPtr<ID3D12Resource> buffer;

	ComPtr<ID3D12Resource> uploadBuffer = createUploadBuffer(data, size);
	if (!uploadBuffer)
		return nullptr;

	D3D12_HEAP_PROPERTIES properties = {};
	properties.Type = D3D12_HEAP_TYPE_DEFAULT;

	CD3DX12_RESOURCE_DESC desc = CD3DX12_RESOURCE_DESC::Buffer(size);

	HRESULT hr = moduleD3D12.getDevice()->CreateCommittedResource(&properties, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&buffer));
	if (FAILED(hr))
	{
		LOG("Error creating default buffer: 0x%08X", hr);
		return nullptr;
	}

	hr = commandAllocator->Reset();
	if (FAILED(hr))
	{
		LOG("Could not reset command allocator: 0x%08X", hr);
		return nullptr;
	}

	hr = commandList->Reset(commandAllocator.Get(), nullptr);
	if (FAILED(hr))
	{
		LOG("Could not reset command list: 0x%08X", hr);
		return nullptr;
	}

	commandList->CopyResource(buffer.Get(), uploadBuffer.Get());

	hr = commandList->Close();
	if (FAILED(hr))
	{
		LOG("Record error on command list: 0x%08X", hr);
		return nullptr;
	}

	ID3D12CommandList* commandListArray[] = { commandList.Get() };
	moduleD3D12.getCommandQueue()->ExecuteCommandLists(1, commandListArray);

	moduleD3D12.flush();

	return buffer;
}

bool ModuleResources::createCommandAllocator() {

	HRESULT hr = moduleD3D12.getDevice()->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE::D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocator));
	if (FAILED(hr))
	{
		LOG("Loading %s failed: 0x%08X", "Command allocator", hr);
		return false;
	}
	
	return true;
}

bool ModuleResources::createCommandList() {

	HRESULT hr = moduleD3D12.getDevice()->CreateCommandList1(0,
		D3D12_COMMAND_LIST_TYPE::D3D12_COMMAND_LIST_TYPE_DIRECT,
		D3D12_COMMAND_LIST_FLAGS::D3D12_COMMAND_LIST_FLAG_NONE,
		IID_PPV_ARGS(&commandList));
	if (FAILED(hr))
	{
		LOG("Loading %s failed: 0x%08X", "Command list", hr);
		return false;
	}

	return true;
}