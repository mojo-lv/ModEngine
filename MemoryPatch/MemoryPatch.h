#pragma once

void ApplyMemoryPatch(const INIReader& ini);
void PatchSaveFileCheck();

void PatchDebugMenuMisc();
void PatchDebugMenuHook(uintptr_t hookAddress);
void PatchNpcListHook(uintptr_t hookAddress);
void PatchNpcDamageHook(uintptr_t hookAddress);
void PatchDbgCamNpcCtrlHook(uintptr_t hookAddress);
void PatchDbgCamFreeHook(uintptr_t hookAddress, bool arg2);

void PatchNpcAnimHook(uintptr_t hookAddress);
void PatchNpcAnimCancelHook(uintptr_t hookAddress);
void PatchNpcTurnHook(uintptr_t hookAddress);
void PatchNpcMoveHook(uintptr_t hookAddress);

void PatchCallHook(uintptr_t hookAddress);

void PatchSyncHpHook(uintptr_t hookAddress);
void PatchSyncSpHook(uintptr_t hookAddress);
void PatchSendEffectHook(uintptr_t hookAddress);
void PatchReceiveEffectHook(uintptr_t hookAddress);
void PatchLockOnPlayerHook(uintptr_t hookAddress);
void PatchLodParamHook(uintptr_t hookAddress);
void PatchOnline(uint64_t lobbyId);
