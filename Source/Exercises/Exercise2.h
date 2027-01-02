#pragma once

#include "Globals.h"
#include "Module.h"

class ModuleD3D12;

class Exercise2 : public Module
{
public:

	Exercise2(ModuleD3D12& moduleD3D12);

	~Exercise2() {};

	void render() override;

private:

private:

	ModuleD3D12& moduleD3D12;

};