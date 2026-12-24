// CrashNote.h - what a crash leaves behind: crash.txt next to the executable's
// working folder, with the faulting address and the return addresses on the stack
// as offsets into the module. A linker map turns them into names.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cstdio>

namespace pm {
inline LONG WINAPI writeCrashNote(EXCEPTION_POINTERS* e) {
    FILE* f = nullptr;
    if (fopen_s(&f, "crash.txt", "w") == 0 && f) {
        const unsigned long long base = (unsigned long long)GetModuleHandleW(nullptr);
        std::fprintf(f, "code %08lx at %llx\n", e->ExceptionRecord->ExceptionCode,
                     (unsigned long long)e->ExceptionRecord->ExceptionAddress - base);
        const unsigned long long* sp = (const unsigned long long*)e->ContextRecord->Rsp;
        MEMORY_BASIC_INFORMATION info{};
        VirtualQuery(sp, &info, sizeof(info));
        const unsigned long long* end = (const unsigned long long*)((const char*)info.BaseAddress + info.RegionSize);
        for (int i = 0; i < 1500 && sp + i < end; ++i)
            if (sp[i] > base + 0x1000 && sp[i] < base + 0x1000000) std::fprintf(f, "%llx\n", sp[i] - base);
        std::fclose(f);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
}
