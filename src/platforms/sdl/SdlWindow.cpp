// SDL2 window backend: the Mac (SDL2, or sdl2-compat over SDL3) and IRIX.
// C++98 and SDL 2.0.0 calls only, so MIPSpro and old SDL2 builds take it.

#define SDL_MAIN_HANDLED
#include "yiphopLog.h"
#include "HostWindow.h"

#include <SDL.h>
#include <stdio.h>

namespace
{
int translateKey(SDL_Keycode k)
{
    if (k >= 'a' && k <= 'z')
        return (int)k;
    if (k >= '0' && k <= '9')
        return (int)k;
    switch (k)
    {
        case SDLK_BACKSPACE: return HostInputEvent::kKeyBackspace;
        case SDLK_TAB: return HostInputEvent::kKeyTab;
        case SDLK_RETURN: return HostInputEvent::kKeyReturn;
        case SDLK_ESCAPE: return HostInputEvent::kKeyEscape;
        case SDLK_SPACE: return HostInputEvent::kKeySpace;
        case SDLK_LEFT: return HostInputEvent::kKeyLeft;
        case SDLK_RIGHT: return HostInputEvent::kKeyRight;
        case SDLK_UP: return HostInputEvent::kKeyUp;
        case SDLK_DOWN: return HostInputEvent::kKeyDown;
        case SDLK_LSHIFT:
        case SDLK_RSHIFT: return HostInputEvent::kKeyShift;
        case SDLK_LCTRL:
        case SDLK_RCTRL:
        case SDLK_LGUI:
        case SDLK_RGUI: return HostInputEvent::kKeyControl;
        case SDLK_LALT:
        case SDLK_RALT: return HostInputEvent::kKeyAlt;
        case SDLK_F1: return HostInputEvent::kKeyF1;
        case SDLK_F2: return HostInputEvent::kKeyF2;
        case SDLK_F3: return HostInputEvent::kKeyF3;
        case SDLK_F4: return HostInputEvent::kKeyF4;
        case SDLK_F5: return HostInputEvent::kKeyF5;
        case SDLK_F6: return HostInputEvent::kKeyF6;
        case SDLK_F7: return HostInputEvent::kKeyF7;
        case SDLK_F8: return HostInputEvent::kKeyF8;
        case SDLK_F9: return HostInputEvent::kKeyF9;
        case SDLK_F10: return HostInputEvent::kKeyF10;
        case SDLK_F11: return HostInputEvent::kKeyF11;
        case SDLK_F12: return HostInputEvent::kKeyF12;
        case SDLK_DELETE: return HostInputEvent::kKeyDelete;
        case SDLK_HOME: return HostInputEvent::kKeyHome;
        case SDLK_END: return HostInputEvent::kKeyEnd;
        case SDLK_PAGEUP: return HostInputEvent::kKeyPageUp;
        case SDLK_PAGEDOWN: return HostInputEvent::kKeyPageDown;
        default:
            if (k > 0 && k < 128)
                return (int)k; // punctuation as ASCII
            return HostInputEvent::kKeyUnknown;
    }
}

class SdlWindow : public HostWindow
{
  public:
    SdlWindow() : window(NULL), renderer(NULL), texture(NULL), width(0), height(0) {}

    virtual ~SdlWindow()
    {
        if (texture)
            SDL_DestroyTexture(texture);
        if (renderer)
            SDL_DestroyRenderer(renderer);
        if (window)
            SDL_DestroyWindow(window);
        SDL_Quit();
    }

    virtual bool open(const char* title, int w, int h, int scale)
    {
        SDL_SetMainReady();
        if (SDL_Init(SDL_INIT_VIDEO) != 0)
        {
            yiphopLog("yiphop: SDL_Init: %s\n", SDL_GetError());
            return false;
        }
        width = w;
        height = h;
        window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w * scale, h * scale,
                                  SDL_WINDOW_ALLOW_HIGHDPI); // a fixed size: --scale picks it
        if (window == NULL)
        {
            yiphopLog("yiphop: SDL_CreateWindow: %s\n", SDL_GetError());
            return false;
        }
        renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_PRESENTVSYNC);
        if (renderer == NULL)
            renderer = SDL_CreateRenderer(window, -1, 0); // e.g. no accelerated renderer
        if (renderer == NULL)
        {
            yiphopLog("yiphop: SDL_CreateRenderer: %s\n", SDL_GetError());
            return false;
        }
        // Keep the frame whole and its proportions at any window size; SDL
        // also maps mouse positions back into frame pixels.
        SDL_RenderSetLogicalSize(renderer, w, h);
        SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "0"); // nearest: sharp pixels
        texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB888, SDL_TEXTUREACCESS_STREAMING, w, h);
        if (texture == NULL)
        {
            yiphopLog("yiphop: SDL_CreateTexture: %s\n", SDL_GetError());
            return false;
        }
        return true;
    }

    // The whole texture is sent and shown once, however many rectangles
    // changed: SDL_RenderPresent can wait for a vertical refresh.
    virtual void presentRects(const uint32_t* pixels, int stride, const HostRect*, int count)
    {
        if (count > 0)
            present(pixels, stride, 0, 0, 0, 0);
    }

    virtual void present(const uint32_t* pixels, int stride, int, int, int, int)
    {
        SDL_UpdateTexture(texture, NULL, pixels, stride * 4);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_RenderClear(renderer);
        SDL_RenderCopy(renderer, texture, NULL, NULL);
        SDL_RenderPresent(renderer);
    }

    virtual bool poll(HostInputEvent& e)
    {
        SDL_Event ev;
        while (SDL_PollEvent(&ev))
        {
            e.type = HostInputEvent::kNone;
            e.key = 0;
            e.repeat = false;
            e.x = e.y = 0;
            e.button = 0;
            e.wheel = 0;
            switch (ev.type)
            {
                case SDL_QUIT:
                    e.type = HostInputEvent::kQuit;
                    return true;
                case SDL_KEYDOWN:
                case SDL_KEYUP:
                    e.type = ev.type == SDL_KEYDOWN ? HostInputEvent::kKeyPress : HostInputEvent::kKeyRelease;
                    e.key = translateKey(ev.key.keysym.sym);
                    e.repeat = ev.key.repeat != 0;
                    if (e.key == HostInputEvent::kKeyUnknown)
                        continue;
                    return true;
                case SDL_MOUSEBUTTONDOWN:
                case SDL_MOUSEBUTTONUP:
                    e.type = ev.type == SDL_MOUSEBUTTONDOWN ? HostInputEvent::kMouseDown : HostInputEvent::kMouseUp;
                    e.x = ev.button.x;
                    e.y = ev.button.y;
                    e.button = ev.button.button == SDL_BUTTON_LEFT ? 1 : ev.button.button == SDL_BUTTON_MIDDLE ? 2 : 3;
                    return true;
                case SDL_MOUSEMOTION:
                    e.type = HostInputEvent::kMouseMove;
                    e.x = ev.motion.x;
                    e.y = ev.motion.y;
                    return true;
                case SDL_MOUSEWHEEL:
                    e.type = HostInputEvent::kWheel;
                    e.wheel = ev.wheel.y;
                    if (e.wheel == 0)
                        continue;
                    return true;
                default:
                    break;
            }
        }
        return false;
    }

  private:
    SDL_Window* window;
    SDL_Renderer* renderer;
    SDL_Texture* texture;
    int width, height;
};
} // namespace

HostWindow* createSdlWindow()
{
    return new SdlWindow();
}
