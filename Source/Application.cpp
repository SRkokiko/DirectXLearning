#include "Globals.h"
#include "Application.h"
#include "ModuleInput.h"
#include "Modules/ModuleD3D12.h"
#include "Modules/ModuleResources.h"
#include "Exercises/Exercise1.h"
#include "Exercises/Exercise2.h"


Application::Application(int argc, wchar_t** argv, void* hWnd)
{
    modules.push_back(std::make_unique<ModuleInput>((HWND)hWnd));

    auto moduleD3D12Owned = std::make_unique<ModuleD3D12>((HWND)hWnd);
    moduleD3D12 = moduleD3D12Owned.get();

    modules.push_back(std::move(moduleD3D12Owned));

    auto moduleResourcesOwned = std::make_unique<ModuleResources>(*moduleD3D12);
    auto moduleResources = moduleResourcesOwned.get();
    modules.push_back(std::move(moduleResourcesOwned));

    // Exercises
    modules.push_back(std::make_unique<Exercise1>(*moduleD3D12));
    modules.push_back(std::make_unique<Exercise2>(*moduleD3D12, *moduleResources));
}

Application::~Application()
{
    cleanUp();

	while (!modules.empty())
    {
        modules.pop_back();
    }
}
 
bool Application::init()
{
	bool ret = true;

	for(auto it = modules.begin(); it != modules.end() && ret; ++it)
		ret = (*it)->init();

    lastMilis = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

	return ret;
}

void Application::update()
{
    using namespace std::chrono_literals;

    // Update milis
    uint64_t currentMilis = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();

    elapsedMilis = currentMilis - lastMilis;
    lastMilis = currentMilis;
    tickSum -= tickList[tickIndex];
    tickSum += elapsedMilis;
    tickList[tickIndex] = elapsedMilis;
    tickIndex = (tickIndex + 1) % MAX_FPS_TICKS;

    if (!app->paused)
    {
        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->update();

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->preRender();

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->render();

        for (auto it = modules.begin(); it != modules.end(); ++it)
            (*it)->postRender();
    }
}

bool Application::cleanUp()
{
	bool ret = true;

	for(auto it = modules.rbegin(); it != modules.rend() && ret; ++it)
		ret = (*it)->cleanUp();

	return ret;
}

bool Application::resize(UINT width, UINT height) {
    if (moduleD3D12) {
        return moduleD3D12->resize(width, height);
    } 

    return true;
}
