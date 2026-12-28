#include "scripthook.h"

#include <cstring>

namespace scripthook {
namespace {

using ScriptRegisterFn = void (*)(HMODULE, void (*)());
using ScriptUnregisterFn = void (*)(HMODULE);
using ScriptWaitFn = void (*)(DWORD);
using GetStaticPtrFn = UINT64* (*)(const char*, int);
using NativeInitFn = void (*)(UINT64);
using NativePushFn = void (*)(UINT64);
using NativeCallFn = UINT64* (*)();
using DrawTextFn = void (*)(float, float, const char*, int, int, int, int, int, float, int);
using DrawRectFn = void (*)(float, float, float, float, int, int, int, int, float);

ScriptRegisterFn pRegister;
ScriptUnregisterFn pUnregister;
ScriptWaitFn pWait;
GetStaticPtrFn pGetStaticPtr;
NativeInitFn pNativeInit;
NativePushFn pNativePush;
NativeCallFn pNativeCall;
DrawTextFn pDrawText;
DrawRectFn pDrawRect;

template <typename Fn>
bool resolve(HMODULE module, const char* name, Fn& out) {
    out = reinterpret_cast<Fn>(reinterpret_cast<void*>(GetProcAddress(module, name)));
    return out != nullptr;
}

constexpr UINT64 kGetObjectPosition = 0x31201B4C;
constexpr UINT64 kSetObjectPosition = 0xC5D796F8;
constexpr UINT64 kSetObjectOrientation = 0xC8A4EE74;
constexpr UINT64 kGetPhysInstFromObject = 0xDB70DF0C;
constexpr UINT64 kSetPropVelocity = 0x28425D8C;
constexpr UINT64 kSetPropAngularVelocity = 0x544BCE48;

template <typename... Args>
UINT64 callNative(UINT64 hash, Args... args) {
    pNativeInit(hash);
    (pNativePush(args), ...);
    const UINT64* result = pNativeCall();
    return result ? *result : 0;
}

UINT64 handle(int32_t object) { return static_cast<uint32_t>(object); }

// Natives write vectors with each component in its own 8 bytes, as measured in the game.
struct NativeVec3 {
    alignas(8) float x;
    alignas(8) float y;
    alignas(8) float z;
};
static_assert(sizeof(NativeVec3) == 24);

// As arguments, vectors are passed as two values: x and y together, then z.
void setVector(UINT64 hash, int32_t object, const Vec3& v) {
    UINT64 packed[2] = {};
    std::memcpy(packed, &v, sizeof v);
    callNative(hash, handle(object), packed[0], packed[1]);
}

} // namespace

bool init() {
    HMODULE module = GetModuleHandleA("ScriptHookRDR.dll");
    if (!module) module = LoadLibraryA("ScriptHookRDR.dll");
    return module
        && resolve(module, "?scriptRegister@@YAXPEAUHINSTANCE__@@P6AXXZ@Z", pRegister)
        && resolve(module, "?scriptUnregister@@YAXPEAUHINSTANCE__@@@Z", pUnregister)
        && resolve(module, "?scriptWait@@YAXK@Z", pWait)
        && resolve(module, "?getStaticPtr@@YAPEA_KPEBDH@Z", pGetStaticPtr)
        && resolve(module, "?nativeInit@@YAX_K@Z", pNativeInit)
        && resolve(module, "?nativePush64@@YAX_K@Z", pNativePush)
        && resolve(module, "?nativeCall@@YAPEA_KXZ", pNativeCall)
        && resolve(module, "?drawText@@YAXMMPEBDHHHHHMH@Z", pDrawText)
        && resolve(module, "?drawRect@@YAXMMMMHHHHM@Z", pDrawRect);
}

void registerScript(HMODULE module, void (*scriptMain)()) { pRegister(module, scriptMain); }
void unregisterScript(HMODULE module) { pUnregister(module); }
void wait(DWORD ms) { pWait(ms); }

unsigned char* staticsBase(const char* scriptPath) {
    return reinterpret_cast<unsigned char*>(pGetStaticPtr(scriptPath, 0));
}

Vec3 objectPosition(int32_t object) {
    NativeVec3 out{};
    callNative(kGetObjectPosition, handle(object), reinterpret_cast<UINT64>(&out));
    return {out.x, out.y, out.z};
}

void setObjectPosition(int32_t object, const Vec3& position) { setVector(kSetObjectPosition, object, position); }
void setObjectOrientation(int32_t object, const Vec3& orientation) { setVector(kSetObjectOrientation, object, orientation); }

void stopObject(int32_t object) {
    NativeVec3 zero{};
    const UINT64 physInst = callNative(kGetPhysInstFromObject, handle(object)) & 0xFFFFFFFF;
    if (!physInst) return;
    callNative(kSetPropVelocity, physInst, reinterpret_cast<UINT64>(&zero));
    callNative(kSetPropAngularVelocity, physInst, reinterpret_cast<UINT64>(&zero));
}

void drawText(float x, float y, const char* text, COLORREF color, float size) {
    pDrawText(x, y, text, GetRValue(color), GetGValue(color), GetBValue(color), 255, FontDroid, size, 0);
}

void drawPanel(float x, float y, float width, float height) {
    pDrawRect(x, y, width, height, 0, 0, 0, 175, 0.002f);
}

} // namespace scripthook
