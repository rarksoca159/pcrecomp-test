#include <SDL.h>
#include <cstdint>
#include <string>
#include <unistd.h>
extern "C" {
#include "host.h"
#include "win32hle.h"
}

/* SDLActivity supplies the imported game directory as argv[1]. */
extern "C" int SDL_main(int argc, char** argv) {
    if (argc < 2 || !argv || !argv[1] || !argv[1][0]) {
        return 10;
    }
    const std::string gameDir(argv[1]);
    if (chdir(gameDir.c_str()) != 0) {
        return 11;
    }
    const std::string exePath = gameDir + "/SpinWin.exe";
    hle_set_drive('C', gameDir.c_str());
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER) != 0) {
        return 12;
    }
#ifdef __ANDROID__
    /* Start SDL text input so committed Android keyboard characters arrive as SDL_TEXTINPUT. */
    SDL_StartTextInput();
#endif
    recomp_host_init();
    if (hle_screen_open("Spin & Win", 1, 0) != 0) {
        SDL_Quit();
        return 13;
    }
    if (recomp_host_boot_permissive(exePath.c_str()) != 0) {
        SDL_Quit();
        return 14;
    }
    const uint32_t result = recomp_host_run();
    SDL_Quit();
    return static_cast<int>(result);
}
