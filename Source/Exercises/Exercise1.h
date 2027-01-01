#pragma once

#include "Globals.h"
#include "Module.h"

class ModuleD3D12;

class Exercise1 : public Module
{
public:

	Exercise1(ModuleD3D12& moduleD3D12);

	~Exercise1() {};

	void render() override;

private:

private:

	ModuleD3D12& moduleD3D12;

};