#include "games.h"
#include "scripthook.h"

namespace {

bool g_registered = false;

void scriptMain() {
    while (true) {
        games::poker();
        games::blackjack();
        games::liarsDice();
        games::horseshoes();
        games::fiveFingerFillet();
        games::armWrestling();
        scripthook::wait(0);
    }
}

} // namespace

BOOL WINAPI DllMain(HMODULE module, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        if (scripthook::init()) {
            scripthook::registerScript(module, scriptMain);
            g_registered = true;
        }
    } else if (reason == DLL_PROCESS_DETACH && !reserved && g_registered) {
        scripthook::unregisterScript(module);
    }
    return TRUE;
}
