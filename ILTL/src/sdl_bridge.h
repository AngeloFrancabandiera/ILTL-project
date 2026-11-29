#pragma once

#include <SDL3/SDL.h>

namespace SDL_bridge
{
    // to be called on startup to create main window
    void init( void);

    // valid after call to SdlBridge_init
    SDL_GPUDevice* getDevice( void);

    // valid after call to SdlBridge_init
    SDL_Window* getWindow( void);

} // namespace SDL_bridge

