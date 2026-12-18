#include "pch.h"
#include "MemoryPatch/MemoryPatch.h"
#include "Online.h"

constexpr uintptr_t HOOK_LOD_PARAM_ADDR = 0x140a2c3d7;
constexpr uintptr_t HOOK_LOCK_ON_PLAYER_ADDR = 0x1409c6634;
constexpr uintptr_t HOOK_PLAYER_DEATH_ADDR = 0x1411d34a0;
constexpr uintptr_t HOOK_SYNC_HP_ADDR = 0x1407ec427;
constexpr uintptr_t HOOK_SYNC_SP_ADDR = 0x1407ec45d;
constexpr uintptr_t HOOK_SEND_EFFECT_ADDR = 0x1409e9dc0;
constexpr uintptr_t HOOK_RECEIVE_EFFECT_ADDR = 0x140a35339;

static uintptr_t* const pWorldChrMan = reinterpret_cast<uintptr_t*>(0x143d7a1e0);
static uintptr_t* const pNPCPlayer = reinterpret_cast<uintptr_t*>(0x143d7a388);
static uintptr_t* const pSession = reinterpret_cast<uintptr_t*>(0x143d67c90);
static bool* const IsInCutscene = reinterpret_cast<bool*>(0x143D7ACBE);

typedef uintptr_t(*t_getChrIns)(uintptr_t);
static t_getChrIns fpGetChrIns = reinterpret_cast<t_getChrIns>(0x1409c31f0);

typedef int64_t(*t_lobbyResult)(void*, uint64_t*);
static t_lobbyResult fpCreateLobbyResult = nullptr;

typedef int32_t(*t_sub_1409f0230)(uintptr_t);
static t_sub_1409f0230 fp_sub_1409f0230 = nullptr;

typedef bool(*t_sub_140694c70)(uintptr_t, uintptr_t);
static t_sub_140694c70 fp_sub_140694c70 = nullptr;

typedef int32_t(*t_sub_1410731f0)(uintptr_t);
static t_sub_1410731f0 fp_sub_1410731f0 = nullptr;

typedef bool(*t_get_state)();
static t_get_state fp_sub_140a91290 = nullptr;
static t_get_state fp_sub_140a90030 = reinterpret_cast<t_get_state>(0x140a90030);

typedef bool(*t_sub_1409f36c0)(uintptr_t);
static t_sub_1409f36c0 fp_sub_1409f36c0 = reinterpret_cast<t_sub_1409f36c0>(0x1409f36c0);

typedef void(*t_sub_1408e7210)(uintptr_t, uint32_t, int32_t*, uint32_t);
static t_sub_1408e7210 fp_sub_1408e7210 = reinterpret_cast<t_sub_1408e7210>(0x1408e7210);

typedef void(*t_sub_140a31480)(uintptr_t, int32_t, void*, void*);
static t_sub_140a31480 fp_sub_140a31480 = reinterpret_cast<t_sub_140a31480>(0x140a31480);

typedef bool(*t_sub_140bfb6d0)(uintptr_t, int32_t);
static t_sub_140bfb6d0 fp_sub_140bfb6d0 = reinterpret_cast<t_sub_140bfb6d0>(0x140bfb6d0);

typedef bool(*t_sub_140bfefb0)(uintptr_t, int32_t);
static t_sub_140bfefb0 fp_sub_140bfefb0 = reinterpret_cast<t_sub_140bfefb0>(0x140bfefb0);

typedef void(*t_sub_1409f4da0)(uintptr_t);
static t_sub_1409f4da0 fp_sub_1409f4da0 = reinterpret_cast<t_sub_1409f4da0>(0x1409f4da0);

typedef void*(*t_sub_1408e64c0)(uintptr_t, uintptr_t*);
static t_sub_1408e64c0 fp_sub_1408e64c0 = nullptr;

typedef void*(*t_sub_140a4a340)(uintptr_t, uintptr_t*);
static t_sub_140a4a340 fp_sub_140a4a340 = reinterpret_cast<t_sub_140a4a340>(0x140a4a340);

typedef void*(*t_sub_1408e65e0)(uintptr_t, uintptr_t*);
static t_sub_1408e65e0 fp_sub_1408e65e0 = reinterpret_cast<t_sub_1408e65e0>(0x1408e65e0);

typedef uintptr_t(*t_sub_1407b2980)(int32_t);
static t_sub_1407b2980 fp_sub_1407b2980 = reinterpret_cast<t_sub_1407b2980>(0x1407b2980);

int64_t HookedCreateLobbyResult(void* arg1, uint64_t* arg2)
{
    if (arg2[1]) {
        std::cout << std::dec << "[online] lobby_id: " << arg2[1] << std::endl;
    } else {
        std::cout << "[online] create lobby failed" << std::endl;
    }
    return fpCreateLobbyResult(arg1, arg2);
}

bool hook_sub_140a91290()
{
    if (*(uint32_t*)(*pSession + 0xdc) == 4) {
        return fp_sub_140a90030();
    }
    return fp_sub_140a91290();
}

int8_t HookedLodParam(uintptr_t arg1, bool arg2, bool arg3)
{
    if (arg3) return 6;
    if (arg2) return 8;

    uint16_t net = *(uint16_t*)(arg1 + 0x78);
    if (!net) return 7;

    if (*(uintptr_t*)(*pWorldChrMan + 0x518 + (net >> 11) * 8)
        != *pWorldChrMan + 0x40) return 7;

    if (*(int32_t*)(arg1 + 0x1ff0) == -2) {
        // Update Lv0
        *(int32_t*)(arg1 + 0x1ff0) = 0;
        *(uint8_t*)(arg1 + 0x1a10) |= 1;
        *(int32_t*)(arg1 + 0x110) = 0;
    }
    return -1;
}

bool HookedLockOnPlayer(uintptr_t arg1)
{
    if (*(uint8_t*)(arg1 + 0x72) & 1) return true;

    if (*(uint8_t*)(arg1 + 0x72) & 2) {
        uintptr_t chr = fpGetChrIns(arg1);
        if (!chr) return true;

        uint16_t net = *(uint16_t*)(chr + 0x78);
        if (!net) return true;

        if (*(uintptr_t*)(*pWorldChrMan + 0x518 + (net >> 11) * 8)
            != *pWorldChrMan + 0x40) return true;
    }

    return false;
}

bool HookedPlayerDeath()
{
    if (*(uint32_t*)(*pSession + 0xdc) == 5) {
        return true;
    }
    return fp_sub_140a90030();
}

void HookedSyncHp(uintptr_t arg1, uint32_t arg2)
{
    if (*(uint32_t*)(arg1 + 0x134) < arg2) {
        *(uint32_t*)(arg1 + 0x134) = arg2;
    }
    *(uint32_t*)(arg1 + 0x130) = arg2;
}

void HookedSyncSp(uintptr_t arg1, uint32_t arg2)
{
    if (*(uint32_t*)(arg1 + 0x14c) < arg2) {
        *(uint32_t*)(arg1 + 0x14c) = arg2;
    }
    *(uint32_t*)(arg1 + 0x148) = arg2;
}

bool HookedSendEffect(uintptr_t arg1, int32_t arg2, uint8_t arg3, uint8_t arg4)
{
    if ((arg2 >= 0) && (arg3 || !arg1 || !fp_sub_1409f36c0(arg1) || arg4)) {
        if (*(uint32_t*)(*pSession + 0xdc) != 5) return false;

        if (arg2 == 40 && !*IsInCutscene) {
            uintptr_t list = *(uintptr_t*)(*(uintptr_t*)(*pWorldChrMan + 0x88) + 0x11D0);
            if (fp_sub_140bfb6d0(list, 4702) && fp_sub_140bfb6d0(list, 4701)) {
                fp_sub_140bfb6d0(list, 4700);
            }
        }

        fp_sub_1408e7210(*pSession, 37, &arg2, 4);
        return false;
    }
    return true;
}

void HookedReceiveEffect(uintptr_t arg1, int32_t arg2, void* arg3, void* arg4)
{
    if (arg2 == 40 && fp_sub_140bfefb0(*(uintptr_t*)(arg1 + 0x11D0), 100253)) {
        // W_AddBlendFingerRightFadeOut
        fp_sub_1409f4da0(arg1);
    }
    fp_sub_140a31480(arg1, arg2, arg3, arg4);
}

int32_t hook_sub_1409f0230(uintptr_t arg1)
{
    if (*(uint32_t*)(*(uintptr_t*)(*(uintptr_t*)(
        arg1 + 0x1ff8) + 0x18) + 0x148) == 0) {
        // Stamina is 0
        return 0x7FFF; // Highest priority
    }

    if (*(uintptr_t*)(*pNPCPlayer + 0x160) == arg1) {
        return 0x7FFE;
    }

    return fp_sub_1409f0230(arg1);
}

bool hook_sub_140694c70(uintptr_t arg1, uintptr_t arg2)
{
    if (arg1 == 0x143afd560 && *(uint32_t*)(*pSession + 0xdc) == 5) {
        // Skip BlockClear2
        return false;
    }
    return fp_sub_140694c70(arg1, arg2);
}

void hook_sub_1408e3090(uintptr_t arg1)
{
    if (fp_sub_1410731f0(*(uintptr_t*)(0x143d948e8))) {
        *(uint32_t*)(arg1 + 0x138) = *(uint32_t*)(*(uintptr_t*)(
                                *(uintptr_t*)(0x143d5aac0) + 8) + 0x8c);
    }
}

int32_t hook_sub_1410731f0(uintptr_t arg1)
{
    if (*(uint32_t*)(*pSession + 0xdc) == 5) {
        return 0;
    }
    return fp_sub_1410731f0(arg1);
}

void* hook_sub_1408e64c0(uintptr_t arg1, uintptr_t* arg2)
{
    fp_sub_1408e64c0(arg1, arg2);
    if (*arg2 || *(uint64_t*)(arg1 + 0xb8)
        || *(uint32_t*)(arg1 + 0xdc) != 5) return arg2;

    uintptr_t sentinel = *(uintptr_t*)(arg1 + 0xc8);
    uintptr_t node = *(uintptr_t*)sentinel;
    while (node != sentinel) {
        uintptr_t rec = fp_sub_1407b2980(*(int32_t*)(node + 0x48));
        if (rec && *(int32_t*)(rec + 0x10) != -1) {
            uintptr_t* pHandle = (uintptr_t*)(node + 0x10);
            if (!fp_sub_140a4a340(*pWorldChrMan, pHandle)) {
                fp_sub_1408e65e0(arg1, pHandle);
                return arg2;
            }
        }
        node = *(uintptr_t*)node;
    }
    return arg2;
}

void EnableOnline(uint64_t lobbyId)
{
    PatchOnline(lobbyId);

    MH_CreateHook(reinterpret_cast<LPVOID>(0x1408e64c0), &hook_sub_1408e64c0,
                reinterpret_cast<LPVOID*>(&fp_sub_1408e64c0));

    MH_CreateHook(reinterpret_cast<LPVOID>(0x1409f0230), &hook_sub_1409f0230,
                reinterpret_cast<LPVOID*>(&fp_sub_1409f0230));

    MH_CreateHook(reinterpret_cast<LPVOID>(0x140694c70), &hook_sub_140694c70,
                reinterpret_cast<LPVOID*>(&fp_sub_140694c70));

    if (MH_CreateHook(reinterpret_cast<LPVOID>(0x1410731f0), &hook_sub_1410731f0,
                reinterpret_cast<LPVOID*>(&fp_sub_1410731f0)) == MH_OK) {
        MH_CreateHook(reinterpret_cast<LPVOID>(0x1408e3090), &hook_sub_1408e3090, NULL);
    }

    if (MH_CreateHook(reinterpret_cast<LPVOID>(HOOK_LOD_PARAM_ADDR), &HookedLodParam, NULL) == MH_OK) {
        MH_EnableHook(reinterpret_cast<LPVOID>(HOOK_LOD_PARAM_ADDR));
        PatchLodParamHook(HOOK_LOD_PARAM_ADDR);
    }

    if (MH_CreateHook(reinterpret_cast<LPVOID>(HOOK_LOCK_ON_PLAYER_ADDR), &HookedLockOnPlayer, NULL) == MH_OK) {
        MH_EnableHook(reinterpret_cast<LPVOID>(HOOK_LOCK_ON_PLAYER_ADDR));
        PatchLockOnPlayerHook(HOOK_LOCK_ON_PLAYER_ADDR);
    }

    if (MH_CreateHook(reinterpret_cast<LPVOID>(HOOK_PLAYER_DEATH_ADDR), &HookedPlayerDeath, NULL) == MH_OK) {
        MH_EnableHook(reinterpret_cast<LPVOID>(HOOK_PLAYER_DEATH_ADDR));
        PatchCallHook(HOOK_PLAYER_DEATH_ADDR);
    }

    if (MH_CreateHook(reinterpret_cast<LPVOID>(HOOK_SYNC_HP_ADDR), &HookedSyncHp, NULL) == MH_OK) {
        MH_EnableHook(reinterpret_cast<LPVOID>(HOOK_SYNC_HP_ADDR));
        PatchSyncHpHook(HOOK_SYNC_HP_ADDR);
    }

    if (MH_CreateHook(reinterpret_cast<LPVOID>(HOOK_SYNC_SP_ADDR), &HookedSyncSp, NULL) == MH_OK) {
        MH_EnableHook(reinterpret_cast<LPVOID>(HOOK_SYNC_SP_ADDR));
        PatchSyncSpHook(HOOK_SYNC_SP_ADDR);
    }

    if (MH_CreateHook(reinterpret_cast<LPVOID>(HOOK_SEND_EFFECT_ADDR), &HookedSendEffect, NULL) == MH_OK) {
        MH_EnableHook(reinterpret_cast<LPVOID>(HOOK_SEND_EFFECT_ADDR));
        PatchSendEffectHook(HOOK_SEND_EFFECT_ADDR);
    }

    if (MH_CreateHook(reinterpret_cast<LPVOID>(HOOK_RECEIVE_EFFECT_ADDR), &HookedReceiveEffect, NULL) == MH_OK) {
        MH_EnableHook(reinterpret_cast<LPVOID>(HOOK_RECEIVE_EFFECT_ADDR));
        PatchReceiveEffectHook(HOOK_RECEIVE_EFFECT_ADDR);
    }

    if (lobbyId == 0) {
        MH_CreateHook(reinterpret_cast<LPVOID>(0x141c0cbe0), &HookedCreateLobbyResult,
                    reinterpret_cast<LPVOID*>(&fpCreateLobbyResult));
    } else {
        MH_CreateHook(reinterpret_cast<LPVOID>(0x140a91290), &hook_sub_140a91290,
                    reinterpret_cast<LPVOID*>(&fp_sub_140a91290));
    }
}
