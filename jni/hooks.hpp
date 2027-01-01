#pragma once
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include "And64InlineHook/And64InlineHook.hpp"
#include <imgui.h>
#include <imgui_impl_opengl3.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <unordered_set>
#include <vector>
#include "config.hpp"
#include "esp_math.hpp"

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "SO2Mod", __VA_ARGS__)

namespace Hooks {
    inline uintptr_t g_il2cppBase = 0;
    inline bool g_imguiInitialized = false;

    inline std::mutex g_playersMutex;
    inline std::unordered_set<void*> g_trackedPlayers;

    using Il2CppStringNewFn = void* (*)(const char* str);
    using GetMainCameraFn   = void* (*)();
    using GetMatrixFn       = Matrix4x4 (*)(void* camera);
    using GetTransformFn    = void* (*)(void* component);
    using SetEulerAnglesFn  = void (*)(void* transform, Vec3 euler);
    using PlayerGetPosFn    = Vec3 (*)(void* player);
    using PlayerGetBoolFn   = bool (*)(void* player);
    using PlayerGetByteFn   = uint8_t (*)(void* player);

    using SetIsRootedFn = void (*)(void* instance, bool value);
    inline SetIsRootedFn orig_SetIsRooted = nullptr;

    inline void Hooked_SetIsRooted(void* instance, bool value) {
        if (Config::State::SpoofRootCheck) value = false;
        if (orig_SetIsRooted) orig_SetIsRooted(instance, value);
    }

    using SetStringFieldFn = void (*)(void* instance, void* il2cppStr);
    inline SetStringFieldFn orig_SetApkHash     = nullptr;
    inline SetStringFieldFn orig_SetContentHash = nullptr;

    inline void* MakeIl2CppString(const char* cstr) {
        if (!cstr || cstr[0] == '\0' || g_il2cppBase == 0) return nullptr;
        auto fn = reinterpret_cast<Il2CppStringNewFn>(g_il2cppBase + Config::VerifiedRva::Il2Cpp_StringNew);
        return fn(cstr);
    }

    inline void Hooked_SetApkHash(void* instance, void* value) {
        if (Config::State::SpoofApkHash && Config::CleanValues::ApkHash[0] != '\0') {
            if (void* spoofed = MakeIl2CppString(Config::CleanValues::ApkHash)) {
                value = spoofed;
            }
        }
        if (orig_SetApkHash) orig_SetApkHash(instance, value);
    }

    inline void Hooked_SetContentHash(void* instance, void* value) {
        if (Config::State::SpoofContentHash && Config::CleanValues::ContentHash[0] != '\0') {
            if (void* spoofed = MakeIl2CppString(Config::CleanValues::ContentHash)) {
                value = spoofed;
            }
        }
        if (orig_SetContentHash) orig_SetContentHash(instance, value);
    }

    using PlayerCtorFn = void (*)(void* instance, void* world, void* z);
    inline PlayerCtorFn orig_PlayerCtor = nullptr;

    inline void Hooked_PlayerCtor(void* instance, void* world, void* z) {
        if (orig_PlayerCtor) orig_PlayerCtor(instance, world, z);
        if (instance) {
            std::lock_guard<std::mutex> lock(g_playersMutex);
            if (g_trackedPlayers.size() < 64) g_trackedPlayers.insert(instance);
        }
    }

    using PlayerCleanupFn = void (*)(void* instance);
    inline PlayerCleanupFn orig_PlayerCleanup = nullptr;

    inline void Hooked_PlayerCleanup(void* instance) {
        if (instance) {
            std::lock_guard<std::mutex> lock(g_playersMutex);
            g_trackedPlayers.erase(instance);
        }
        if (orig_PlayerCleanup) orig_PlayerCleanup(instance);
    }

    inline Vec3 ExtractCameraPos(const Matrix4x4& view) {
        return {
            -(view.m[0] * view.m[12] + view.m[1] * view.m[13] + view.m[2]  * view.m[14]),
            -(view.m[4] * view.m[12] + view.m[5] * view.m[13] + view.m[6]  * view.m[14]),
            -(view.m[8] * view.m[12] + view.m[9] * view.m[13] + view.m[10] * view.m[14])
        };
    }

    inline float Distance3D(const Vec3& a, const Vec3& b) {
        const float dx = a.x - b.x;
        const float dy = a.y - b.y;
        const float dz = a.z - b.z;
        return std::sqrt(dx * dx + dy * dy + dz * dz);
    }

    inline bool ReadCamera(Matrix4x4& outViewProj, Vec3& outCamPos) {
        if (g_il2cppBase == 0) return false;

        auto getMain = reinterpret_cast<GetMainCameraFn>(g_il2cppBase + Config::EspRva::Camera_get_main);
        void* cam = getMain();
        if (!cam) return false;

        auto getView = reinterpret_cast<GetMatrixFn>(g_il2cppBase + Config::EspRva::Camera_get_worldToCameraMatrix);
        auto getProj = reinterpret_cast<GetMatrixFn>(g_il2cppBase + Config::EspRva::Camera_get_projectionMatrix);

        Matrix4x4 view = getView(cam);
        Matrix4x4 proj = getProj(cam);
        outCamPos   = ExtractCameraPos(view);
        outViewProj = Matrix4x4::Multiply(proj, view);
        return true;
    }

    inline void DrawCornerBox(ImDrawList* draw, const Box2D& b, ImU32 col, float thick) {
        const float lw = b.w * 0.25f;
        const float lh = b.h * 0.22f;
        const float x1 = b.x, y1 = b.y, x2 = b.x + b.w, y2 = b.y + b.h;

        draw->AddLine({x1, y1}, {x1 + lw, y1}, col, thick);
        draw->AddLine({x1, y1}, {x1, y1 + lh}, col, thick);
        draw->AddLine({x2, y1}, {x2 - lw, y1}, col, thick);
        draw->AddLine({x2, y1}, {x2, y1 + lh}, col, thick);
        draw->AddLine({x1, y2}, {x1 + lw, y2}, col, thick);
        draw->AddLine({x1, y2}, {x1, y2 - lh}, col, thick);
        draw->AddLine({x2, y2}, {x2 - lw, y2}, col, thick);
        draw->AddLine({x2, y2}, {x2, y2 - lh}, col, thick);
    }

    inline void RenderEnemyEsp(float sw, float sh) {
        Matrix4x4 viewProj{};
        Vec3 camPos{};
        if (!ReadCamera(viewProj, camPos)) return;

        std::vector<void*> snapshot;
        {
            std::lock_guard<std::mutex> lock(g_playersMutex);
            snapshot.assign(g_trackedPlayers.begin(), g_trackedPlayers.end());
        }

        auto getPos  = reinterpret_cast<PlayerGetPosFn>(g_il2cppBase + Config::EspRva::Player_GetPosition);
        auto getBool = reinterpret_cast<PlayerGetBoolFn>(g_il2cppBase + Config::EspRva::Player_GetBoolFlag);
        auto getByte = reinterpret_cast<PlayerGetByteFn>(g_il2cppBase + Config::EspRva::Player_GetByteFlag);

        ImDrawList* draw = ImGui::GetBackgroundDrawList();
        const ImU32 enemyCol = ImGui::ColorConvertFloat4ToU32(
            ImVec4(Config::State::EnemyColor[0], Config::State::EnemyColor[1],
                   Config::State::EnemyColor[2], Config::State::EnemyColor[3])
        );
        const ImU32 teamCol = ImGui::ColorConvertFloat4ToU32(
            ImVec4(Config::State::TeamColor[0], Config::State::TeamColor[1],
                   Config::State::TeamColor[2], Config::State::TeamColor[3])
        );

        for (void* player : snapshot) {
            if (!player) continue;

            const uint8_t teamByte = getByte(player);
            const bool isTeammate  = (static_cast<int>(teamByte) == Config::State::MyTeamByte);
            if (Config::State::EspEnemyOnly && isTeammate) continue;

            const Vec3 pos = getPos(player);
            if (!pos.IsValid()) continue;

            const float dist = Distance3D(camPos, pos);
            if (dist < 0.8f || dist > Config::State::EspMaxDistance) continue;

            Box2D box{};
            if (!EspMath::ComputeBox(pos, viewProj, sw, sh, box)) continue;

            const ImU32 col = isTeammate ? teamCol : enemyCol;

            if (Config::State::BoxStyle == 0) {
                draw->AddRect({box.x, box.y}, {box.x + box.w, box.y + box.h}, col, 0.0f, 0, Config::State::BoxThickness);
            } else {
                DrawCornerBox(draw, box, col, Config::State::BoxThickness);
            }

            if (Config::State::EspShowSnaplines) {
                draw->AddLine({sw * 0.5f, sh}, {box.x + box.w * 0.5f, box.y + box.h}, col, 1.2f);
            }

            if (Config::State::EspShowDistance) {
                char distBuf[24];
                std::snprintf(distBuf, sizeof(distBuf), "%.0fm", dist);
                draw->AddText({box.x, box.y + box.h + 2.0f}, IM_COL32(255, 255, 255, 255), distBuf);
            }

            if (Config::State::EspDebugLabels) {
                char dbg[32];
                std::snprintf(dbg, sizeof(dbg), "B:%u F:%d", teamByte, getBool(player) ? 1 : 0);
                draw->AddText({box.x, box.y - 16.0f}, IM_COL32(255, 230, 80, 255), dbg);
            }
        }
    }

    inline void ApplyStyle() {
        ImGuiStyle& s = ImGui::GetStyle();
        s.WindowRounding = 8.0f;
        s.FrameRounding  = 5.0f;
        s.GrabRounding   = 4.0f;
        s.TabRounding    = 5.0f;
        s.Colors[ImGuiCol_WindowBg]      = ImVec4(0.08f, 0.09f, 0.11f, 0.92f);
        s.Colors[ImGuiCol_TitleBgActive] = ImVec4(0.75f, 0.14f, 0.18f, 1.00f);
        s.Colors[ImGuiCol_CheckMark]     = ImVec4(0.95f, 0.25f, 0.28f, 1.00f);
        s.Colors[ImGuiCol_SliderGrab]    = ImVec4(0.85f, 0.20f, 0.24f, 1.00f);
        s.Colors[ImGuiCol_Button]        = ImVec4(0.20f, 0.22f, 0.27f, 1.00f);
        s.Colors[ImGuiCol_ButtonHovered] = ImVec4(0.75f, 0.18f, 0.22f, 1.00f);
    }

    inline void RenderMenu() {
        if (!Config::State::MenuOpen) return;

        ImGui::SetNextWindowSize(ImVec2(380.0f, 320.0f), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("SO2 Internal [v1.2.0]", &Config::State::MenuOpen)) {
            if (ImGui::BeginTabBar("MainTabs")) {
                if (ImGui::BeginTabItem("ESP")) {
                    ImGui::Checkbox("Enable ESP", &Config::State::EspEnabled);
                    ImGui::Checkbox("Enemy Team Only", &Config::State::EspEnemyOnly);
                    ImGui::SliderInt("My Team Byte (0x90)", &Config::State::MyTeamByte, 0, 4);

                    const char* styles[] = { "Full Box", "Corner Box" };
                    ImGui::Combo("Box Style", &Config::State::BoxStyle, styles, 2);
                    ImGui::Checkbox("Snaplines", &Config::State::EspShowSnaplines);
                    ImGui::Checkbox("Distance (m)", &Config::State::EspShowDistance);
                    ImGui::SliderFloat("Max Distance", &Config::State::EspMaxDistance, 20.0f, 300.0f, "%.0fm");
                    ImGui::SliderFloat("Line Thickness", &Config::State::BoxThickness, 1.0f, 4.0f, "%.1f");
                    ImGui::ColorEdit4("Enemy Color", Config::State::EnemyColor);
                    ImGui::ColorEdit4("Team Color", Config::State::TeamColor);
                    ImGui::EndTabItem();
                }

                if (ImGui::BeginTabItem("Server")) {
                    ImGui::Checkbox("Spoof IsRooted (false)", &Config::State::SpoofRootCheck);
                    ImGui::Checkbox("Spoof ApkHash", &Config::State::SpoofApkHash);
                    ImGui::InputText("Clean ApkHash", Config::CleanValues::ApkHash, sizeof(Config::CleanValues::ApkHash));
                    ImGui::Checkbox("Spoof ContentHash", &Config::State::SpoofContentHash);
                    ImGui::InputText("Clean ContentHash", Config::CleanValues::ContentHash, sizeof(Config::CleanValues::ContentHash));
                    ImGui::TextWrapped("Note: Play Integrity token_ cannot be forged locally.");
                    ImGui::EndTabItem();
                }

                if (ImGui::BeginTabItem("Debug")) {
                    size_t count = 0;
                    {
                        std::lock_guard<std::mutex> lock(g_playersMutex);
                        count = g_trackedPlayers.size();
                    }
                    ImGui::Text("IL2CPP Base: 0x%lx", g_il2cppBase);
                    ImGui::Text("Tracked cxw: %zu", count);
                    ImGui::Checkbox("Show Debug Labels (B/F)", &Config::State::EspDebugLabels);
                    if (ImGui::Button("Clear Tracked List")) {
                        std::lock_guard<std::mutex> lock(g_playersMutex);
                        g_trackedPlayers.clear();
                    }
                    ImGui::EndTabItem();
                }
                ImGui::EndTabBar();
            }
        }
        ImGui::End();
    }

    using EglSwapBuffersFn = EGLBoolean (*)(EGLDisplay dpy, EGLSurface surface);
    inline EglSwapBuffersFn orig_eglSwapBuffers = nullptr;

    inline EGLBoolean Hooked_eglSwapBuffers(EGLDisplay dpy, EGLSurface surface) {
        GLint viewport[4]{};
        glGetIntegerv(GL_VIEWPORT, viewport);
        const float sw = static_cast<float>(viewport[2]);
        const float sh = static_cast<float>(viewport[3]);

        if (!g_imguiInitialized && sw > 0.0f && sh > 0.0f) {
            IMGUI_CHECKVERSION();
            ImGui::CreateContext();
            ApplyStyle();
            ImGui_ImplOpenGL3_Init("#version 300 es");
            g_imguiInitialized = true;
            LOGI("ImGui OpenGL3 initialized (%.0fx%.0f)", sw, sh);
        }

        if (g_imguiInitialized) {
            ImGuiIO& io = ImGui::GetIO();
            io.DisplaySize = ImVec2(sw, sh);

            ImGui_ImplOpenGL3_NewFrame();
            ImGui::NewFrame();

            RenderMenu();
            if (Config::State::EspEnabled) {
                RenderEnemyEsp(sw, sh);
            }

            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        }

        return orig_eglSwapBuffers(dpy, surface);
    }

    inline void InstallAll(uintptr_t il2cppBase) {
        g_il2cppBase = il2cppBase;

        A64HookFunction(reinterpret_cast<void*>(il2cppBase + Config::VerifiedRva::AppVerification_SetIsRooted),
                  reinterpret_cast<void*>(Hooked_SetIsRooted), reinterpret_cast<void**>(&orig_SetIsRooted));

        A64HookFunction(reinterpret_cast<void*>(il2cppBase + Config::VerifiedRva::AppVerification_SetApkHash),
                  reinterpret_cast<void*>(Hooked_SetApkHash), reinterpret_cast<void**>(&orig_SetApkHash));

        A64HookFunction(reinterpret_cast<void*>(il2cppBase + Config::VerifiedRva::AppVerification_SetContentHash),
                  reinterpret_cast<void*>(Hooked_SetContentHash), reinterpret_cast<void**>(&orig_SetContentHash));

        A64HookFunction(reinterpret_cast<void*>(il2cppBase + Config::EspRva::Player_Ctor),
                  reinterpret_cast<void*>(Hooked_PlayerCtor), reinterpret_cast<void**>(&orig_PlayerCtor));

        A64HookFunction(reinterpret_cast<void*>(il2cppBase + Config::EspRva::Player_Cleanup),
                  reinterpret_cast<void*>(Hooked_PlayerCleanup), reinterpret_cast<void**>(&orig_PlayerCleanup));

        A64HookFunction(reinterpret_cast<void*>(&eglSwapBuffers),
                  reinterpret_cast<void*>(Hooked_eglSwapBuffers), reinterpret_cast<void**>(&orig_eglSwapBuffers));

        LOGI("All hooks installed");
    }
}
