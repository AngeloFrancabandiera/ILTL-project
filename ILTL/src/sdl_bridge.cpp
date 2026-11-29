#include "sdl_bridge.h"
#include <string>

namespace SDL_bridge
{
    SDL_Window* window = NULL;
    SDL_GPUDevice* gpu_device = NULL;

    void init( void)
    {
        // 1. Inizializzazione di SDL3 (Video)
        if (!SDL_Init(SDL_INIT_VIDEO))
        {
            SDL_Log("SDL_Init filed with code: %s", SDL_GetError());
            throw std::string("SDL_Init filed with code");
        }

        // 2. Creazione della Finestra
        SDL_WindowFlags window_flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_MAXIMIZED | SDL_WINDOW_HIGH_PIXEL_DENSITY;
        window = SDL_CreateWindow("Realtime Log Viewer", 1280, 800, window_flags);
        if (window == nullptr)
        {
            SDL_Log("SDL_CreateWindow failed: %s", SDL_GetError());
            SDL_Quit();
            throw std::string("SDL_CreateWindow filed with code");
        }

        // Select GPU device
        gpu_device = SDL_CreateGPUDevice(
            SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL,
            true, // debug of driver, if enabled
            nullptr
        );

        if (gpu_device == nullptr)
        {
            SDL_Log("SDL_CreateGPUDevice failed with code: %s", SDL_GetError());
            SDL_DestroyWindow(window);
            SDL_Quit();
            throw std::string("SDL_CreateGPUDevice filed with code");
        }

        // Collega la finestra al device GPU
        if (!SDL_ClaimWindowForGPUDevice(gpu_device, window))
        {
            SDL_Log("SDL_ClaimWindowForGPUDevice failed with code: %s", SDL_GetError());
            SDL_DestroyGPUDevice(gpu_device);
            SDL_DestroyWindow(window);
            SDL_Quit();
            throw std::string("SDL_ClaimWindowForGPUDevice filed with code");
        }
    }


    SDL_GPUDevice* getDevice( void)
    {
        return gpu_device;
    }


    SDL_Window* getWindow( void)
    {
        return window;
    }


} // namespace SDL_bridge

