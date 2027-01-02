#include <SDL2/SDL.h>
#include <SDL2/SDL_vulkan.h>
#include "app.h"

int window_width = 800;
int window_height = 800;

int main(int argc, char* argv[]) {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("vulkan-test", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 800, SDL_WINDOW_SHOWN | SDL_WINDOW_VULKAN);
    bool is_open = true;
    SDL_Event event;
    App app(window_width, window_height, [&](VkInstance instance) -> VkSurfaceKHR {
        VkSurfaceKHR surface;
        SDL_Vulkan_CreateSurface(window, instance, &surface);
        return surface;
    });
    app.init();
    while(is_open) {
        while (SDL_PollEvent(&event)) {
            if(event.type == SDL_QUIT) {
                is_open = false;
                break;
            }
        }
    }
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}