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

	return createFactory();
}

void ModuleD3D12::update()
{
}

void ModuleD3D12::preRender()
{
}

void ModuleD3D12::postRender()
{
}

void ModuleD3D12::render()
{
}

bool ModuleD3D12::cleanUp()
{
	return true;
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