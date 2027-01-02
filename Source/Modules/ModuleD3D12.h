#pragma once

#include "Globals.h"
#include "Module.h"

#include <dxgi1_6.h>

class ModuleD3D12 : public Module
{
public:

	ModuleD3D12(HWND hWnd);

	~ModuleD3D12() {};

	bool init() override;

	void update() override;

	void preRender() override;

	void postRender() override;

	void render() override;

	bool cleanUp() override;

	void flush();

	bool resize(UINT width, UINT height);

	ID3D12GraphicsCommandList* getCommandList() const {
		return commandList.Get();
	}

	ID3D12CommandQueue* getCommandQueue() const {
		return commandQueue.Get();
	}

	ID3D12Device5* getDevice() const {
		return device.Get();
	}

	D3D12_CPU_DESCRIPTOR_HANDLE getCurrentRtvHandle() const;

private:

	void enableDebugLayer();
	bool createFactory();
	bool createDevice();

	bool createCommandQueue();
	bool createCommandAllocators();
	bool createCommandList();

	bool createSwapChain();
	bool createRtvHeap();
	bool createRenderTargetViews();

	bool createFence();

	void waitForGPU(UINT64 fenceValue);

private:

	HWND hWnd = nullptr;
	ComPtr<IDXGIFactory6> factory;
	ComPtr<IDXGIAdapter4> adapter;
	ComPtr<ID3D12Device5> device;

	ComPtr<ID3D12CommandQueue> commandQueue;
	ComPtr<ID3D12CommandAllocator> commandAllocators[FRAMES_IN_FLIGHT];
	ComPtr<ID3D12GraphicsCommandList> commandList;

	ComPtr<IDXGISwapChain4> swapChain;
	ComPtr<ID3D12DescriptorHeap> rtvHeap;

	ComPtr<ID3D12Resource> buffers[FRAMES_IN_FLIGHT];
	UINT rtvDescriptorSize = 0;

	ComPtr<ID3D12Fence> fence;
	UINT64 lastSignaledValue = 0;
	UINT64 fenceSignals[FRAMES_IN_FLIGHT] = {};
	HANDLE eventHandle = nullptr;

};