#include "pch.h"
#include "MemoryPatch.h"

static void PatchMemory(uintptr_t targetAddress, const std::vector<uint8_t>& patchBytes)
{
    if (!patchBytes.empty()) {
        DWORD oldProtect;
        if (VirtualProtect((LPVOID)targetAddress, patchBytes.size(), PAGE_EXECUTE_READWRITE, &oldProtect)) {
            memcpy((LPVOID)targetAddress, patchBytes.data(), patchBytes.size());
            VirtualProtect((LPVOID)targetAddress, patchBytes.size(), oldProtect, &oldProtect); // Restore original protection
        }
    }
}

void ApplyMemoryPatch(const INIReader& ini)
{
    uintptr_t baseAddress = (uintptr_t)GetModuleHandleW(nullptr);

    size_t offset, start, pos, valSize;
    uint8_t byte;
    for (const auto& key : ini.Keys("memory")) {
        std::string valStr = ini.GetString("memory", key, "");
        if (!valStr.empty()) {
            std::vector<uint8_t> bytes;
            valSize = valStr.size();
            start = 0;
            while (start < valSize) {
                pos = valStr.find(' ', start);
                if (pos == std::string::npos) {
                    pos = valSize;
                }
                if (pos > start) {
                    byte = static_cast<uint8_t>(std::stoul(valStr.substr(start, pos - start), nullptr, 16));
                    bytes.push_back(byte);
                }
                start = pos + 1;
            }

            offset = std::stoull(key, nullptr, 16);
            PatchMemory(baseAddress + offset, bytes);
        }
    }
}

void PatchSaveFileCheck()
{
    std::vector<uint8_t> bytes = {0x66, 0x90};
    PatchMemory(0x141B3C5AF, bytes);
    bytes = {0xEB};
    PatchMemory(0x140DFAB11, bytes);
    PatchMemory(0x140DFCC32, bytes);
}

void PatchDebugMenuMisc()
{
    // Default HP
    std::vector<uint8_t> bytes = {0x8b, 0x81, 0x34, 0x01, 0x00, 0x00};
    PatchMemory(0x140bd718b, bytes);

    // Default Stamina
    bytes = {0x44};
    PatchMemory(0x140bd73e1, bytes);

    // Set HP/MP/SP/arts point [push enter]
    bytes = {0x44, 0x89, 0x6c, 0x24, 0x20, 0x4c, 0x8d, 0x0d, 0xb2, 0x43, 0x00, 0x00,
            0x4c, 0x8b, 0xc3, 0x48, 0x8d, 0x15, 0xe8, 0xb5, 0x20, 0x02, 0x48, 0x8b, 0xcf,
            0xe8, 0x00, 0xd1, 0xff, 0xff, 0xe9, 0x69, 0x01, 0x00, 0x00};
    PatchMemory(0x1407c1c32, bytes);
    bytes = {0xeb, 0x1c};
    PatchMemory(0x1407c1edc, bytes);
    // BaseMaxHp
    bytes = {0x8b, 0x4b, 0x20, 0x89, 0xc8, 0xeb, 0x0d};
    PatchMemory(0x1407c604f, bytes);
    // MaxMp
    bytes[2] = 0x2c;
    PatchMemory(0x1407c60a1, bytes);
    // BaseMaxSp
    bytes[2] = 0x3c;
    PatchMemory(0x1407c60f3, bytes);

    // CharacterId Max 99999999
    bytes = {0xff, 0xe0, 0xf5, 0x05};
    PatchMemory(0x1409fdffc, bytes);

    // FPS
    bytes = {0x33};
    PatchMemory(0x142bcefaa, bytes);
    PatchMemory(0x142bcefda, bytes);

    /*  je 0x140c10988
        mov rcx, rax
        call 0x140a4a210
        mov rdi, rax
        jmp short 0x140c108de  */
    bytes = {0x0f, 0x84, 0xdb, 0x00, 0x00, 0x00,
            0x48, 0x89, 0xc1,
            0xe8, 0x5b, 0x99, 0xe3, 0xff,
            0x48, 0x89, 0xc7,
            0xeb, 0x24};
    PatchMemory(0x140c108a7, bytes);
}

void PatchDebugMenuHook(uintptr_t hookAddress)
{
    std::vector<uint8_t> bytes = {0xE8};
    PatchMemory(hookAddress, bytes);

    bytes = {0xC3};
    PatchMemory(0x142650400, bytes);
    PatchMemory(0x14261E660, bytes);
    PatchMemory(0x142619690, bytes);

    bytes = {0xB0, 0x01};
    PatchMemory(0x1409791C0, bytes);
    PatchMemory(0x1409791D0, bytes);
    PatchMemory(0x1409791E0, bytes);
    PatchMemory(0x141187590, bytes);
};

void PatchNpcListHook(uintptr_t hookAddress)
{
    // call
    std::vector<uint8_t> bytes = {0xE8};
    PatchMemory(hookAddress, bytes);

    // jmp short 0x140614f3f
    bytes = {0xEB, 0x25};
    PatchMemory(hookAddress + 5, bytes);
}

void PatchNpcDamageHook(uintptr_t hookAddress)
{
    // movzx ecx, word [rcx+rbx*2]; call
    std::vector<uint8_t> bytes = {0x0F, 0xB7, 0x0C, 0x59, 0xE8};
    PatchMemory(hookAddress - 4, bytes);

    // cmp ah, 0x0; nop
    bytes = {0x80, 0xFC, 0x00, 0x90};
    PatchMemory(hookAddress + 5, bytes);
}

void PatchDbgCamNpcCtrlHook(uintptr_t hookAddress)
{
    // mov rcx, rbx; call
    std::vector<uint8_t> bytes = {0x48, 0x8B, 0xCB, 0xE8};
    PatchMemory(hookAddress - 3, bytes);
}

void PatchDbgCamFreeHook(uintptr_t hookAddress, bool arg2)
{
    // call
    std::vector<uint8_t> bytes = {0xE8};
    PatchMemory(hookAddress, bytes);

    // test al, al
    bytes = {0x84, 0xC0};
    PatchMemory(hookAddress + 5, bytes);

    if (arg2) {
        // mov rdx, rdi
        std::vector<uint8_t> bytes = {0x48, 0x89, 0xFA};
        PatchMemory(hookAddress - 3, bytes);
    }
}

void PatchNpcAnimHook(uintptr_t hookAddress)
{
    /*  mov edx, 0xffffffff
        cmp edi, 0xb
        ja short 0x1407e385b
        jmp short 0x1407e384e  */
    std::vector<uint8_t> bytes = {0xba, 0xff, 0xff, 0xff, 0xff,
                                0x83, 0xff, 0x0b,
                                0x77, 0x17,
                                0xeb, 0x08};
    PatchMemory(hookAddress - 33, bytes);

    // mov edx, dword [rbx+rax*4+0x90]; call
    bytes = {0x8B, 0x94, 0x83, 0x90, 0x00, 0x00, 0x00, 0xE8};
    PatchMemory(hookAddress - 7, bytes);

    // jmp short 0x1407e3866
    bytes = {0xeb, 0x04};
    PatchMemory(hookAddress + 5, bytes);
}

void PatchNpcAnimCancelHook(uintptr_t hookAddress)
{
    // mov r8b, 0x17; jmp short 0x140b52058
    std::vector<uint8_t> bytes = {0x41, 0xb0, 0x17, 0xeb, 0x07};
    PatchMemory(0x140b5204c, bytes);

    /*  mov r8b, 0x4e
        mov rdx, rdi
        mov rcx, rsi
        call         */
    bytes = {0x41, 0xb0, 0x4e,
            0x48, 0x89, 0xfa,
            0x48, 0x89, 0xf1,
            0xe8};
    PatchMemory(hookAddress - 9, bytes);

    // mov rcx, rax; nop
    bytes = {0x48, 0x89, 0xc1, 0x90};
    PatchMemory(hookAddress + 5, bytes);
}

void PatchNpcTurnHook(uintptr_t hookAddress)
{
    // mov r8, qword [rax+0x10]
    // mov rax, qword [r8+0x1ff8]
    std::vector<uint8_t> bytes = {0x4c, 0x8b, 0x40, 0x10, 0x49, 0x8b, 0x80};
    PatchMemory(0x1407daa6d, bytes);

    // call
    bytes = {0xE8};
    PatchMemory(hookAddress, bytes);

    // mov rdx, rax; nop
    bytes = {0x48, 0x89, 0xc2, 0x90};
    PatchMemory(hookAddress + 5, bytes);
}

void PatchNpcMoveHook(uintptr_t hookAddress)
{
    /*  mov r9b, byte [rsi+0x2d1]
        mov r8b, bl
        mov rcx, rdi
        call        */
    std::vector<uint8_t> bytes = {0x44, 0x8a, 0x8e, 0xd1, 0x02, 0x00, 0x00,
                                0x41, 0x88, 0xd8,
                                0x48, 0x89, 0xf9,
                                0xe8};
    PatchMemory(hookAddress - 0xd, bytes);

    // test al, al
    bytes = {0x84, 0xc0};
    PatchMemory(hookAddress + 5, bytes);
}

void PatchCallHook(uintptr_t hookAddress)
{
    // call
    std::vector<uint8_t> bytes = {0xE8};
    PatchMemory(hookAddress, bytes);
}

void PatchSyncHpHook(uintptr_t hookAddress)
{
    // call
    std::vector<uint8_t> bytes = {0xE8};
    PatchMemory(hookAddress, bytes);

    // mov eax, dword [rbx+0x130]; nop
    bytes = {0x8b, 0x83, 0x30, 0x01, 0x00, 0x00, 0x66, 0x90};
    PatchMemory(0x1407eed7a, bytes);
}

void PatchSyncSpHook(uintptr_t hookAddress)
{
    // call
    std::vector<uint8_t> bytes = {0xE8};
    PatchMemory(hookAddress, bytes);

    // mov eax, dword [rbx+0x148]; nop
    bytes = {0x8b, 0x83, 0x48, 0x01, 0x00, 0x00, 0x66, 0x90};
    PatchMemory(0x1407eed84, bytes);
}

void PatchLockOnPlayerHook(uintptr_t hookAddress)
{
    /*  movzx eax, byte [rdi+0x72]
        and al, 0x1
        cmp byte [r14+0x29c9], 0x0
        je short 0x1409c6639
        mov rcx, rdi
        nop; call        */
    std::vector<uint8_t> bytes = {0x0f, 0xb6, 0x47, 0x72,
                        0x24, 0x01,
                        0x41, 0x80, 0xbe, 0xc9, 0x29, 0x00, 0x00, 0x00,
                        0x74, 0x09,
                        0x48, 0x89, 0xf9,
                        0x90, 0xe8};
    PatchMemory(hookAddress - 0x14, bytes);
}

void PatchOnline(uint64_t lobbyId)
{
    // Goods usable online‌
    std::vector<uint8_t> bytes = {0xeb};
    PatchMemory(0x140852836, bytes);
    bytes = {0x0f, 0xb6, 0xcb, 0xeb, 0x13};
    PatchMemory(0x140852b08, bytes);

    // Hide FDP_ text
    bytes = {0xe8, 0xc6, 0x30, 0x9f, 0xff};
    PatchMemory(0x140c7db35, bytes);

    // White/Red Phantom
    bytes = {0xe8, 0x3b, 0x2d, 0x11, 0x00};
    PatchMemory(0x1408e2430, bytes);

    // Send control NPC data‌
    bytes = {0x20, 0x01};
    PatchMemory(0x1407dece1, bytes);

    // Receive‌ Effects
    bytes = {0xcf};
    PatchMemory(0x140a35338, bytes);

    // Send Effects
    bytes = {0x75, 0xbe, 0x0f, 0x1f, 0x40, 0x00};
    PatchMemory(0x1409e9db3, bytes);
    bytes = {0x74, 0xb5, 0x0f, 0x1f, 0x40, 0x00};
    PatchMemory(0x1409e9dbc, bytes);
    bytes = {0x74, 0xa5, 0x0f, 0x1f, 0x40, 0x00};
    PatchMemory(0x1409e9dcc, bytes);
    bytes = {0xeb, 0x8a, 0x0f, 0x1f, 0x00};
    PatchMemory(0x1409e9dde, bytes);
    bytes = {
        0xE9, 0x85, 0x01, 0x00, 0x00,                         // 0x1409E9D65: jmp 0x1409E9EEF

        0x40, 0x84, 0xFF,                                     // 0x1409E9D6A: test dil, dil
        0x0F, 0x85, 0x7C, 0x01, 0x00, 0x00,                   // 0x1409E9D6D: jne 0x1409E9EEF; skip broadcast if dil != 0

        0x85, 0xED,                                           // 0x1409E9D73: test ebp, ebp
        0x78, 0xEE,                                           // 0x1409E9D75: js 0x1409E9D65; skip if effectId is negative

        0x89, 0x6C, 0x24, 0x20,                               // 0x1409E9D77: mov dword [rsp+0x20], ebp; effectId
        0x4C, 0x8D, 0x44, 0x24, 0x20,                         // 0x1409E9D7B: lea r8, [rsp+0x20]
        0x41, 0xB9, 0x04, 0x00, 0x00, 0x00,                   // 0x1409E9D80: mov r9d, 4
        0xBA, 0x25, 0x00, 0x00, 0x00,                         // 0x1409E9D86: mov edx, 0x25; type 37
        0x48, 0x8B, 0x0D, 0xFE, 0xDE, 0x37, 0x03,             // 0x1409E9D8B: mov rcx, qword [0x143D67C90]; session manager

        0xE8, 0x79, 0xD4, 0xEF, 0xFF,                         // 0x1409E9D92: call 0x1408E7210; broadcast to remote members

        0x40, 0x32, 0xFF,                                     // 0x1409E9D97: xor dil, dil
        0xE9, 0x50, 0x01, 0x00, 0x00,                         // 0x1409E9D9A: jmp 0x1409E9EEF
    };
    PatchMemory(0x1409E9D65, bytes);

    if (lobbyId == 0) {
        // Create Lobby
        bytes = {0x5b};
        PatchMemory(0x1408e2921, bytes);
        bytes = {0x1B, 0x52, 0xFA, 0x5E, 0x27, 0x59, 0x85, 0x53,
                0x20, 0x00, 0x28, 0x00, 0x43, 0x00, 0x72, 0x00,
                0x65, 0x00, 0x61, 0x00, 0x74, 0x00, 0x65, 0x00,
                0x20, 0x00, 0x4C, 0x00, 0x6F, 0x00, 0x62, 0x00,
                0x62, 0x00, 0x79, 0x00, 0x29, 0x00, 0x00, 0x00};
        PatchMemory(0x1429fa880, bytes);
    } else {
        // CHR_TYPE
        bytes = {0x00};
        PatchMemory(0x1408aee10, bytes);

        // jmp 0x140679166
        std::vector<uint8_t> bytes = {0xe9, 0x69, 0x01, 0x00, 0x00};
        PatchMemory(0x140678ff8, bytes);

        // mov dword [rax+0xaec], ecx; jmp short 0x140832c50
        bytes = {0x89, 0x88, 0xec, 0x0a, 0x00, 0x00, 0xeb, 0x0a};
        PatchMemory(0x140832c3e, bytes);

        // jmp
        bytes = {0xeb};
        PatchMemory(0x140a73d34, bytes);

        // mov al, bl; xor al, 0x1
        bytes = {0x88, 0xd8, 0x34, 0x01};
        PatchMemory(0x141be071b, bytes);

        // jmp short 0x141c0eb69
        bytes = {0xeb, 0x17};
        PatchMemory(0x141c0eb50, bytes);

        /*  mov rdi, rcx
            mov rax, 0000000000000000
            mov qword [rcx+0x3e8], rax
            jmp short 0x141c0cb37  */
        bytes = {0x48, 0x8b, 0xf9,
                0x48, 0xb8, 0x00, 0x00, 0x00, 0x00,
                0x00, 0x00, 0x00, 0x00,
                0x48, 0x89, 0x81, 0xe8, 0x03, 0x00, 0x00,
                0xeb, 0x0b};
        for (size_t i = 0; i < 8; ++i) {
            bytes[i + 5] = static_cast<uint8_t>((lobbyId >> (i * 8)) & 0xFF);
        }
        PatchMemory(0x141c0cb16, bytes);

        // Join Lobby
        bytes = {0xb3, 0x7d};
        PatchMemory(0x1408e2b49, bytes);
        bytes = {0xA0, 0x52, 0x65, 0x51, 0x27, 0x59, 0x85, 0x53,
                0x20, 0x00, 0x28, 0x00, 0x4A, 0x00, 0x6F, 0x00,
                0x69, 0x00, 0x6E, 0x00, 0x20, 0x00, 0x4C, 0x00,
                0x6F, 0x00, 0x62, 0x00, 0x62, 0x00, 0x79, 0x00,
                0x29, 0x00, 0x00, 0x00};
        PatchMemory(0x1429fa900, bytes);
    }
}
