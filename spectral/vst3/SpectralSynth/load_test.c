#include <windows.h>
#include <stdio.h>

// VST3 standard IUnknown/IPluginFactory interface
typedef struct {
    void* vtable;
} IPluginFactory;

typedef IPluginFactory* (WINAPI *GetPluginFactory)(void);

int main() {
    HMODULE mod = LoadLibraryW(L"C:\\Program Files\\Common Files\\VST3\\Spectral Synth.vst3\\Contents\\x86_64-win\\Spectral Synth.vst3");
    if (!mod) {
        printf("LoadLibrary failed: %lu\n", GetLastError());
        return 1;
    }
    printf("LoadLibrary OK: 0x%p\n", mod);

    GetPluginFactory factory = (GetPluginFactory)GetProcAddress(mod, "GetPluginFactory");
    if (!factory) {
        printf("GetPluginFactory not found: %lu\n", GetLastError());
        return 2;
    }
    printf("GetPluginFactory addr: 0x%p\n", factory);

    IPluginFactory* iface = factory();
    if (!iface) {
        printf("factory returned NULL\n");
        return 3;
    }
    printf("IPluginFactory OK: 0x%p\n", iface);
    return 0;
}
