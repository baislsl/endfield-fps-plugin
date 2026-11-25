#include <chrono>
#include <cstdint>
#include <cstring>
#include <dispatch/dispatch.h>
#include <dlfcn.h>
#include <mach-o/dyld.h>
#include <mach-o/getsect.h>
#include <objc/message.h>
#include <objc/runtime.h>
#include <os/log.h>
#include <optional>

namespace {

constexpr int kTargetFPS = 120;
constexpr unsigned kMaxStartupAttempts = 480;
constexpr char kUnityPath[] = "@rpath/UnityFramework.framework/UnityFramework";

using ResolveICall = void *(*)(const char *);
using SetFrameRate = void (*)(int);
using GetFrameRate = int (*)();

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

SetFrameRate setFrameRate = nullptr;
GetFrameRate getFrameRate = nullptr;

void maintainFrameRate(void *) {
    using Clock = std::chrono::steady_clock;
    const auto now = Clock::now();
    // The first check runs when Unity is ready. Check frequently for the next
    // minute because the game can reapply its saved frame rate during startup.
    static const auto startupEnds = now + std::chrono::seconds(60);
    static std::optional<int> previous;
    const int current = getFrameRate();
    if (current != previous) {
        os_log(OS_LOG_DEFAULT, "[endfield-fps-plugin] Unity target readback=%{public}d (desired=%{public}d)",
               current, kTargetFPS);
        previous = current;
    }
    if (current != kTargetFPS) setFrameRate(kTargetFPS);

    // After startup, trade a slower correction for fewer timer wakeups.
    const int64_t delay = now < startupEnds ? NSEC_PER_SEC : 10 * NSEC_PER_SEC;
    dispatch_after_f(dispatch_time(DISPATCH_TIME_NOW, delay),
                     dispatch_get_main_queue(), nullptr, maintainFrameRate);
}

enum class InstallResult { waiting, finished };

InstallResult install() {
    if (!unityIsRendering()) return InstallResult::waiting;

    void *unity = dlopen(kUnityPath, RTLD_LAZY | RTLD_NOLOAD);
    if (!unity) return InstallResult::waiting;

    const auto resolve = reinterpret_cast<ResolveICall>(dlsym(unity, "il2cpp_resolve_icall"));
    if (!resolve) {
        dlclose(unity);
        os_log_error(OS_LOG_DEFAULT, "[endfield-fps-plugin] Missing Unity IL2CPP exports");
        return InstallResult::finished;
    }

    void *entry = resolve("UnityEngine.Application::set_targetFrameRate(System.Int32)");
    if (!entry) entry = resolve("UnityEngine.Application::set_targetFrameRate");
    if (!entry) {
        dlclose(unity);
        return InstallResult::waiting;
    }

    void *getter = resolve("UnityEngine.Application::get_targetFrameRate()");
    if (!getter) getter = resolve("UnityEngine.Application::get_targetFrameRate");
    const auto text = unityText(resolve);
    if (!text.contains(reinterpret_cast<uintptr_t>(entry), sizeof(uint32_t)) ||
        !text.contains(reinterpret_cast<uintptr_t>(getter), sizeof(uint32_t))) {
        os_log_error(OS_LOG_DEFAULT, "[endfield-fps-plugin] Could not validate Unity frame-rate accessors");
        dlclose(unity);
        return InstallResult::finished;
    }

    // Keep Unity loaded while the main-queue callback uses these entry points.
    setFrameRate = reinterpret_cast<SetFrameRate>(entry);
    getFrameRate = reinterpret_cast<GetFrameRate>(getter);
    maintainFrameRate(nullptr);
    return InstallResult::finished;
}

void installWhenReady(void *) {
    static unsigned attempts = 0;
    if (install() == InstallResult::finished) return;
    if (++attempts == kMaxStartupAttempts) {
        os_log_error(OS_LOG_DEFAULT, "[endfield-fps-plugin] Timed out waiting for Unity");
        return;
    }
    dispatch_after_f(dispatch_time(DISPATCH_TIME_NOW, NSEC_PER_SEC / 4),
                     dispatch_get_main_queue(), nullptr, installWhenReady);
}

__attribute__((constructor)) void start() {
    dispatch_async_f(dispatch_get_main_queue(), nullptr, installWhenReady);
}

} // namespace
