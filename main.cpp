#include <SDL3/SDL.h>
#include <SDL3/SDL_init.h>


int main(int argc, char **argv) {
  SDL_Window* window;
  SDL_Init(SDL_INIT_VIDEO);
  window = SDL_CreateWindow("vulkan-test", 800, 800, SDL_WINDOW_RESIZABLE);
  bool is_open = true;
  while(is_open) {
    SDL_Event event;
    while(SDL_PollEvent(&event)){
      switch (event.type) {
        case SDL_EVENT_QUIT:
          is_open = false;
          break;
      }
    }
  }
  SDL_DestroyWindow(window);
  SDL_Quit();
  return 0;
}