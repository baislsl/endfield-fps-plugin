#include <cstdint>
#include <cstring>
#include <dispatch/dispatch.h>
#include <dlfcn.h>
#include <dobby.h>
#include <mach-o/dyld.h>
#include <mach-o/getsect.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <os/log.h>

namespace {

constexpr int kTargetFPS = 120;
constexpr unsigned kMaxStartupAttempts = 480;
constexpr char kUnityPath[] = "@rpath/UnityFramework.framework/UnityFramework";
constexpr uint32_t kSetterPrologue[] = {
    0xa9be4ff4, 0xa9017bfd, 0x910043fd, 0xaa0003f3,
};

using ResolveICall = void *(*)(const char *);
using SetFrameRate = void (*)(int);
using GetFrameRate = int (*)();

void *originalSetter = nullptr;

struct TextSection {
    uintptr_t start = 0;
    uint64_t size = 0;

    bool contains(uintptr_t address, size_t length) const {
        return address % alignof(uint32_t) == 0 && address >= start &&
               length <= size && address - start <= size - length;
    }
};

TextSection unityText(ResolveICall resolve) {
    Dl_info image{};
    if (!dladdr(reinterpret_cast<void *>(resolve), &image) ||
        !std::strstr(image.dli_fname, "/UnityFramework.framework/UnityFramework")) {
        return {};
    }

    const auto count = _dyld_image_count();
    for (uint32_t index = 0; index < count; ++index) {
        const auto *header = _dyld_get_image_header(index);
        if (header != image.dli_fbase) continue;
        const auto *text = getsectbynamefromheader_64(
            reinterpret_cast<const mach_header_64 *>(header), "__TEXT", "__text");
        if (text) return {text->addr + _dyld_get_image_vmaddr_slide(index), text->size};
        break;
    }
    return {};
}

uintptr_t setterBody(void *entry, TextSection text) {
    auto address = reinterpret_cast<uintptr_t>(entry);
    if (!text.contains(address, sizeof(uint32_t))) return 0;

    // Some Unity builds expose an icall stub consisting of a single ARM64 B.
    const auto instruction = *reinterpret_cast<const uint32_t *>(address);
    if ((instruction & 0xfc000000u) == 0x14000000u) {
        int64_t offset = instruction & 0x03ffffffu;
        if (offset & 0x02000000) offset -= 0x04000000;
        address += offset * static_cast<int64_t>(sizeof(uint32_t));
    }

    if (!text.contains(address, sizeof(kSetterPrologue)) ||
        std::memcmp(reinterpret_cast<const void *>(address), kSetterPrologue,
                    sizeof(kSetterPrologue)) != 0) {
        return 0;
    }
    return address;
}

void lockFrameRate(int) {
    reinterpret_cast<SetFrameRate>(originalSetter)(kTargetFPS);
}

bool unityIsRendering() {
    const auto framework = objc_getClass("UnityFramework");
    if (!framework) return false;

    // Unity creates its display link after player initialization. IL2CPP
    // exports can be present before it is safe to call them.
    const auto sendObject = reinterpret_cast<id (*)(id, SEL)>(objc_msgSend);
    const auto getInstance = sel_registerName("getInstance");
    if (!class_getClassMethod(framework, getInstance)) return false;
    const auto instance = sendObject(reinterpret_cast<id>(framework), getInstance);
    const auto appController = sel_registerName("appController");
    if (!class_getInstanceMethod(framework, appController)) return false;
    const auto controller = sendObject(instance, appController);
    if (!controller) return false;
    const auto displayLink = class_getInstanceVariable(object_getClass(controller), "_displayLink");
    return displayLink && object_getIvar(controller, displayLink);
}

void reportFrameRate(void *getter) {
    const int current = reinterpret_cast<GetFrameRate>(getter)();
    os_log(OS_LOG_DEFAULT, "[Endfield120FPS] Unity target requested 120 FPS (readback=%{public}d)",
           current);
}

enum class InstallResult { waiting, finished };

InstallResult install() {
    if (!unityIsRendering()) return InstallResult::waiting;

    void *unity = dlopen(kUnityPath, RTLD_LAZY | RTLD_NOLOAD);
    if (!unity) return InstallResult::waiting;

    const auto resolve = reinterpret_cast<ResolveICall>(dlsym(unity, "il2cpp_resolve_icall"));
    if (!resolve) {
        dlclose(unity);
        os_log_error(OS_LOG_DEFAULT, "[Endfield120FPS] Missing Unity IL2CPP exports");
        return InstallResult::finished;
    }

    void *entry = resolve("UnityEngine.Application::set_targetFrameRate(System.Int32)");
    if (!entry) entry = resolve("UnityEngine.Application::set_targetFrameRate");
    if (!entry) {
        dlclose(unity);
        return InstallResult::waiting;
    }

    const auto text = unityText(resolve);
    const auto address = setterBody(entry, text);
    if (!address) {
        os_log_error(OS_LOG_DEFAULT, "[Endfield120FPS] Unsupported Unity frame-rate setter");
    } else if (DobbyHook(reinterpret_cast<void *>(address), reinterpret_cast<void *>(lockFrameRate),
                         &originalSetter) != 0 || !originalSetter) {
        os_log_error(OS_LOG_DEFAULT, "[Endfield120FPS] Could not install the frame-rate hook");
    } else {
        // Apply the target even if the game already chose a frame rate during startup.
        lockFrameRate(kTargetFPS);
        void *getter = resolve("UnityEngine.Application::get_targetFrameRate()");
        if (!getter) getter = resolve("UnityEngine.Application::get_targetFrameRate");
        if (text.contains(reinterpret_cast<uintptr_t>(getter), sizeof(uint32_t))) {
            // The setter applies the request on a later Unity update.
            dispatch_after_f(dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC),
                             dispatch_get_main_queue(), getter, reportFrameRate);
        } else {
            os_log(OS_LOG_DEFAULT, "[Endfield120FPS] Unity FPS hook installed, requested 120 FPS");
        }
    }
    dlclose(unity);
    return InstallResult::finished;
}

void installWhenReady(void *) {
    static unsigned attempts = 0;
    if (install() == InstallResult::finished) return;
    if (++attempts == kMaxStartupAttempts) {
        os_log_error(OS_LOG_DEFAULT, "[Endfield120FPS] Timed out waiting for Unity");
        return;
    }
    dispatch_after_f(dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC / 4),
                     dispatch_get_main_queue(), nullptr, installWhenReady);
}

__attribute__((constructor)) void start() {
    dispatch_async_f(dispatch_get_main_queue(), nullptr, installWhenReady);
}

} // namespace
