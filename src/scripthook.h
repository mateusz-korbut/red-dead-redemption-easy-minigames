#pragma once

#include <windows.h>

#include <cstdint>

// ScriptHookRDR exports, resolved at runtime. The exports use MSVC name mangling,
// so linking against ScriptHookRDR.lib does not work with MinGW.
namespace scripthook {

enum Font { FontDefault = 0, FontDroid = 1 };

// Loads ScriptHookRDR.dll if needed. Returns false if any export is missing.
bool init();

void registerScript(HMODULE module, void (*scriptMain)());
void unregisterScript(HMODULE module);
void wait(DWORD ms);

// Returns null when the script is not running.
unsigned char* staticsBase(const char* scriptPath);

struct Vec3 {
    float x, y, z; // y is up
};

// Game functions for script objects, called by hash. Orientation is in degrees.
Vec3 objectPosition(int32_t object);
void setObjectPosition(int32_t object, const Vec3& position);
void setObjectOrientation(int32_t object, const Vec3& orientation);
void stopObject(int32_t object);

void drawText(float x, float y, const char* text, COLORREF color, float size);
void drawPanel(float x, float y, float width, float height);

} // namespace scripthook
