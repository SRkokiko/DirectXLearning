#pragma once

#include "Globals.h"
#include "Module.h"

class ModuleD3D12;
class ModuleResources;

struct Vertex {
	float x; 
	float y; 
	float z;
};

class Exercise2 : public Module
{
public:

	Exercise2(ModuleD3D12& moduleD3D12, ModuleResources& moduleResources);

	~Exercise2() {};

	bool init() override;

	void render() override;

private:

private:

	ModuleD3D12& moduleD3D12;
	ModuleResources& moduleResources;

	ComPtr<ID3D12Resource> buffer;
	D3D12_VERTEX_BUFFER_VIEW bufferView = {};

};