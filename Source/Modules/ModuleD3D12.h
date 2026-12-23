#pragma once

#include "Globals.h"
#include "Module.h"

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

private:

	HWND hWnd;
	
};