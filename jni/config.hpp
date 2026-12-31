#pragma once
#include <cstdint>

namespace Config {
    constexpr const char* TARGET_LIB = "libil2cpp.so";

    // Verified against api-il2cpp.txt, dump.cs, integrity_full.txt (Standoff 2 v1.2.0)
    namespace VerifiedRva {
        constexpr uintptr_t Il2Cpp_StringNew               = 0x68E1234;
        constexpr uintptr_t AppVerification_SetIsRooted    = 0x9B84684;
        constexpr uintptr_t AppVerification_SetApkHash     = 0x9B82EC8;
        constexpr uintptr_t AppVerification_SetContentHash = 0x9B89740;
        constexpr uintptr_t AppVerification_InternalWrite  = 0x9B86148;
        constexpr uintptr_t Integrity_ProcessAsync         = 0xA858C3C;
    }

    // Verified against esp_offsets.txt & player_details.txt (Standoff 2 v1.2.0)
    namespace EspRva {
        constexpr uintptr_t Camera_get_main                = 0x7361AD0;
        constexpr uintptr_t Camera_get_worldToCameraMatrix = 0x734B32C;
        constexpr uintptr_t Camera_get_projectionMatrix    = 0x734CD0C;

        constexpr uintptr_t Player_Ctor                    = 0xA122EF8;
        constexpr uintptr_t Player_GetPosition             = 0xA12BC54;
        constexpr uintptr_t Player_GetBoolFlag             = 0xA13C35C;
        constexpr uintptr_t Player_GetByteFlag             = 0xA138CD4;
        constexpr uintptr_t Player_Cleanup                 = 0xA134888;
    }

    namespace CleanValues {
        inline char ApkHash[128]     = "";
        inline char ContentHash[128] = "";
    }

    namespace State {
        inline bool  MenuOpen           = true;

        inline bool  EspEnabled         = true;
        inline bool  EspEnemyOnly       = true;
        inline int   MyTeamByte         = 1;
        inline int   BoxStyle           = 1;
        inline bool  EspShowSnaplines   = true;
        inline bool  EspShowDistance    = true;
        inline bool  EspDebugLabels     = false;
        inline float EspMaxDistance     = 150.0f;
        inline float BoxThickness       = 2.0f;
        inline float EnemyColor[4]      = { 1.0f, 0.18f, 0.18f, 1.0f };
        inline float TeamColor[4]       = { 0.18f, 0.75f, 1.0f, 1.0f };
        inline float PlayerHeightMeters = 1.80f;
        inline float PlayerWidthRatio   = 0.45f;

        inline bool  SpoofRootCheck     = true;
        inline bool  SpoofApkHash       = false;
        inline bool  SpoofContentHash   = false;
    }
}
