#include <pthread.h>
#include <unistd.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include "config.hpp"
#include "hooks.hpp"

namespace {
    uintptr_t FindLibraryBase(const char* libName) {
        FILE* fp = std::fopen("/proc/self/maps", "r");
        if (!fp) return 0;

        char line[512];
        uintptr_t base = 0;
        while (std::fgets(line, sizeof(line), fp)) {
            if (std::strstr(line, libName)) {
                base = std::strtoull(line, nullptr, 16);
                break;
            }
        }
        std::fclose(fp);
        return base;
    }

    void* MainThread(void*) {
        uintptr_t base = 0;
        while (base == 0) {
            base = FindLibraryBase(Config::TARGET_LIB);
            usleep(100000);
        }
        LOGI("Found %s at 0x%lx", Config::TARGET_LIB, base);
        Hooks::InstallAll(base);
        return nullptr;
    }
}

__attribute__((constructor))
void EntryPoint() {
    pthread_t tid;
    pthread_create(&tid, nullptr, MainThread, nullptr);
    pthread_detach(tid);
}
