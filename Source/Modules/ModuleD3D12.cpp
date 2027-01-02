#include "Globals.h"
#include "ModuleD3D12.h"

ModuleD3D12::ModuleD3D12(HWND hWnd) : hWnd(hWnd)
{
}

bool ModuleD3D12::init()
{
#ifdef _DEBUG
	enableDebugLayer();
#endif

	return createFactory() && createDevice() && createCommandQueue() 
		&& createCommandAllocators() && createCommandList() && createSwapChain()
		&& createRtvHeap() && createRenderTargetViews() && createFence();
}

void ModuleD3D12::update()
{
}

void ModuleD3D12::preRender()
{
	UINT32 currentBuffer = swapChain->GetCurrentBackBufferIndex();

	waitForGPU(fenceSignals[currentBuffer]);


	HRESULT hr = commandAllocators[currentBuffer]->Reset();
	if (FAILED(hr))
	{
		LOG("Could not reset command allocator: 0x%08X", hr);
		return;
	}

	hr = commandList->Reset(commandAllocators[currentBuffer].Get(), nullptr);
	if (FAILED(hr))
	{
		LOG("Could not reset command list: 0x%08X", hr);
		return;
	}

	CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(buffers[currentBuffer].Get(), D3D12_RESOURCE_STATES::D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATES::D3D12_RESOURCE_STATE_RENDER_TARGET);
	commandList->ResourceBarrier(1, &barrier);

}

void ModuleD3D12::postRender()
{
	UINT32 currentBuffer = swapChain->GetCurrentBackBufferIndex();
	CD3DX12_RESOURCE_BARRIER barrier = CD3DX12_RESOURCE_BARRIER::Transition(buffers[currentBuffer].Get(), D3D12_RESOURCE_STATES::D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATES::D3D12_RESOURCE_STATE_PRESENT);
	commandList->ResourceBarrier(1, &barrier);

	HRESULT hr = commandList->Close();
	if (FAILED(hr))
	{
		LOG("Record error on command list: 0x%08X", hr);
		return;
	}

	ID3D12CommandList* commandListArray[] = { commandList.Get() };
	commandQueue->ExecuteCommandLists(1, commandListArray);
	hr = swapChain->Present(1, 0);
	if (FAILED(hr))
	{
		LOG("Could not swap buffers: 0x%08X", hr);
	}

	hr = commandQueue->Signal(fence.Get(), ++lastSignaledValue);
	if (SUCCEEDED(hr)) {
		fenceSignals[currentBuffer] = lastSignaledValue;
	}
	else {
		LOG("Could not signal fence: 0x%08X", hr);
	}
}

void ModuleD3D12::render()
{
}

bool ModuleD3D12::cleanUp()
{
	flush();

	if (eventHandle) {
		CloseHandle(eventHandle);
		eventHandle = nullptr;
	}

	return true;
}

D3D12_CPU_DESCRIPTOR_HANDLE ModuleD3D12::getCurrentRtvHandle() const {

	UINT32 currentBuffer = swapChain->GetCurrentBackBufferIndex();
	CD3DX12_CPU_DESCRIPTOR_HANDLE cpuDescriptorHandle(rtvHeap->GetCPUDescriptorHandleForHeapStart(), currentBuffer, rtvDescriptorSize);

	return cpuDescriptorHandle;
}

void ModuleD3D12::enableDebugLayer() {

	ComPtr<ID3D12Debug> debug;
	HRESULT hr = D3D12GetDebugInterface(IID_PPV_ARGS(&debug));
	if (SUCCEEDED(hr)) {
		debug->EnableDebugLayer();
	}
	else {
		LOG("Loading %s failed: 0x%08X", "Debug layer", hr);
	}
}

bool ModuleD3D12::createFactory() {

	UINT flag = 0;
#ifdef _DEBUG
	flag = DXGI_CREATE_FACTORY_DEBUG;
#endif

	HRESULT hr = CreateDXGIFactory2(flag, IID_PPV_ARGS(&factory));

	if (FAILED(hr))
	{
		LOG("Loading %s failed: 0x%08X", "Factory", hr);
		return false;
	}


	return true;
}

bool ModuleD3D12::createDevice() {

	HRESULT hr = factory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE, IID_PPV_ARGS(&adapter));
	if (FAILED(hr))
	{
		LOG("Loading %s failed: 0x%08X", "Adapter", hr);
		return false;
	}

	hr = D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&device));
	if (FAILED(hr))
	{
		LOG("Loading %s failed: 0x%08X", "Device", hr);
		return false;
	}

	DXGI_ADAPTER_DESC1 desc = {};
	adapter->GetDesc1(&desc);

	LOG("Device setup for GPU %ls", desc.Description);

	return true;
}

bool ModuleD3D12::createCommandQueue() {

	D3D12_COMMAND_QUEUE_DESC desc = {};
	desc.Type = D3D12_COMMAND_LIST_TYPE::D3D12_COMMAND_LIST_TYPE_DIRECT;
	desc.Priority = D3D12_COMMAND_QUEUE_PRIORITY::D3D12_COMMAND_QUEUE_PRIORITY_NORMAL;
	desc.Flags = D3D12_COMMAND_QUEUE_FLAGS::D3D12_COMMAND_QUEUE_FLAG_NONE;
	desc.NodeMask = 0;

	HRESULT hr = device->CreateCommandQueue(&desc, IID_PPV_ARGS(&commandQueue));
	if (FAILED(hr))
	{
		LOG("Loading %s failed: 0x%08X", "Command queue", hr);
		return false;
	}

	return true;
}

bool ModuleD3D12::createCommandAllocators() {

	for (unsigned int i = 0; i < FRAMES_IN_FLIGHT; i++) {
		HRESULT hr = device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE::D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&commandAllocators[i]));
		if (FAILED(hr))
		{
			LOG("Loading %s failed: 0x%08X", "Command allocator", hr);
			return false;
		}
	}

	return true;
}

bool ModuleD3D12::createCommandList() {

	HRESULT hr = device->CreateCommandList1(0, 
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

bool ModuleD3D12::createSwapChain() {
	assert(hWnd);

	RECT rect = {};
	if (!GetClientRect(hWnd, &rect)) {
		LOG("Could not get window sizes");
		return false;
	}

	long windowWidth = rect.right - rect.left;
	long windowHeight = rect.bottom - rect.top;

	DXGI_SWAP_CHAIN_DESC1 swapChainDesc = {};
	swapChainDesc.Width = static_cast<UINT>(windowWidth);
	swapChainDesc.Height = static_cast<UINT>(windowHeight);
	swapChainDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	swapChainDesc.Stereo = FALSE; 
	swapChainDesc.SampleDesc = { 1, 0 }; 
	swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; 
	swapChainDesc.BufferCount = FRAMES_IN_FLIGHT;
	swapChainDesc.Scaling = DXGI_SCALING_STRETCH; 
	swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD; 
	swapChainDesc.AlphaMode = DXGI_ALPHA_MODE_UNSPECIFIED; 
	swapChainDesc.Flags = 0; 

	ComPtr<IDXGISwapChain1> swapChain1;
	HRESULT hr = factory->CreateSwapChainForHwnd(commandQueue.Get(), hWnd, &swapChainDesc, nullptr, nullptr, &swapChain1);
	if (FAILED(hr))
	{
		LOG("Loading %s failed: 0x%08X", "Swap chain 1", hr);
		return false;
	}

	hr = swapChain1.As(&swapChain);
	if (FAILED(hr))
	{
		LOG("Loading %s failed: 0x%08X", "Swap chain 4", hr);
		return false;
	}

	return true;
}

bool ModuleD3D12::createRtvHeap() {

	D3D12_DESCRIPTOR_HEAP_DESC rtvDescriptorHeapDesc = {};
	rtvDescriptorHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
	rtvDescriptorHeapDesc.NumDescriptors = FRAMES_IN_FLIGHT;
	rtvDescriptorHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
	rtvDescriptorHeapDesc.NodeMask = 0;

	HRESULT hr = device->CreateDescriptorHeap(&rtvDescriptorHeapDesc, IID_PPV_ARGS(&rtvHeap));
	if (FAILED(hr))
	{
		LOG("Loading %s failed: 0x%08X", "Descriptor heap", hr);
		return false;
	}

	rtvDescriptorSize = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);

	return true;
}

bool ModuleD3D12::createRenderTargetViews() {

	D3D12_CPU_DESCRIPTOR_HANDLE cpuDescriptorHandle = rtvHeap->GetCPUDescriptorHandleForHeapStart();

	for (unsigned int i = 0; i < FRAMES_IN_FLIGHT; i++) {
		HRESULT hr = swapChain->GetBuffer(i, IID_PPV_ARGS(&buffers[i]));
		if (FAILED(hr))
		{
			LOG("Loading %s failed: 0x%08X", "Buffer", hr);
			return false;
		}

		device->CreateRenderTargetView(buffers[i].Get(), nullptr, cpuDescriptorHandle);
		cpuDescriptorHandle.ptr += rtvDescriptorSize;
	}

	return true;
}

bool ModuleD3D12::createFence() {

	HRESULT hr = device->CreateFence(lastSignaledValue, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence));
	if (FAILED(hr))
	{
		LOG("Loading %s failed: 0x%08X", "Fence", hr);
		return false;
	}

	eventHandle = CreateEvent(nullptr, FALSE, FALSE, nullptr);
	if (!eventHandle)
	{
		LOG("Setting up %s failed: %lu", "Event", GetLastError());
		return false;
	}
	
	return true;
}

void ModuleD3D12::waitForGPU(UINT64 fenceValue) {
	UINT64 completedValue = fence->GetCompletedValue();
	if (completedValue < fenceValue) {
		HRESULT hr = fence->SetEventOnCompletion(fenceValue, eventHandle);
		if (SUCCEEDED(hr))
			WaitForSingleObject(eventHandle, INFINITE);
		else
			LOG("Setting up event for fence failed: 0x%08X", hr);
	}
}


void ModuleD3D12::flush() {
	if (commandQueue && fence) {
		HRESULT hr = commandQueue->Signal(fence.Get(), ++lastSignaledValue);
		if (SUCCEEDED(hr)) {
			waitForGPU(lastSignaledValue);
		}
		else {
			LOG("Could not signal fence: 0x%08X", hr);
		}
	}
}

bool ModuleD3D12::resize(UINT width, UINT height) {
	if (width == 0 || height == 0) 
		return true;

	if (!swapChain)
		return true;

	DXGI_SWAP_CHAIN_DESC1 desc = {};
	HRESULT hr = swapChain->GetDesc1(&desc);
	if (SUCCEEDED(hr))
	{
		if (width == desc.Width && height == desc.Height) {
			return true;
		}
	}
	else {
		LOG("Could not recover current windows sizes: 0x%08X", hr);
	}
	

	flush();

	for (unsigned int i = 0; i < FRAMES_IN_FLIGHT; i++) {
		buffers[i].Reset();
	}

	hr = swapChain->ResizeBuffers(FRAMES_IN_FLIGHT, width, height, DXGI_FORMAT_UNKNOWN, 0);
	if (FAILED(hr))
	{
		LOG("Could not resize buffers: 0x%08X", hr);
		return false;
	}

	if (!createRenderTargetViews()) {
		LOG("Rtv views recreation failed");
		return false;
	}

	return true;
}