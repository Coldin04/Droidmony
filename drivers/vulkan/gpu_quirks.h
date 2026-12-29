// What the Vulkan front must do differently for some GPUs. The choice is made once from the kernel driver's
// name of the GPU and never changes, so callers ask for a behaviour instead of testing the GPU themselves.
#pragma once
#include <fcntl.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

// The GPUs the front has its own rules for. Anything else is left to Turnip as it is.
enum class GpuModel {
    Other,      // no adjustments
    Adreno640,  // Snapdragon 855/855+ on old KGSL kernels: see GpuQuirks
};

// One field per behaviour rather than per GPU.
struct GpuQuirks {
    // Draw from system memory without UBWC: Turnip is loaded with TU_DEBUG=sysmem,noubwc.
    bool turnipSystemMemory;
    // Offer the HPS blur effects (frosted glass) to HarmonyOS.
    bool hpsBlur;
};

// Model names the KGSL driver reports: "Adreno640", "Adreno640v2", also "Adreno 640".
inline GpuModel ParseKgslGpuModel(const char* name)
{
    static constexpr char kPrefix[] = "Adreno";
    if (name == nullptr || strncmp(name, kPrefix, sizeof(kPrefix) - 1) != 0) return GpuModel::Other;
    const char* p = name + sizeof(kPrefix) - 1;
    while (*p == ' ' || *p == '\t') ++p;
    if (strncmp(p, "640", 3) != 0) return GpuModel::Other;
    // "640v2" is still an Adreno 640; another digit would be another model.
    return (p[3] >= '0' && p[3] <= '9') ? GpuModel::Other : GpuModel::Adreno640;
}

inline GpuQuirks QuirksForGpu(GpuModel model)
{
    switch (model) {
        // On old KGSL kernels (Linux 4.14, e.g. Snapdragon 855 phones) Turnip's tiled, UBWC-compressed memory
        // raised zero-address page faults in render_service and the HPS blur path was unstable; the kernel
        // could crash once the home screen was shown (#31).
        case GpuModel::Adreno640:
            return GpuQuirks{ /*turnipSystemMemory=*/true, /*hpsBlur=*/false };
        case GpuModel::Other:
        default:
            return GpuQuirks{ /*turnipSystemMemory=*/false, /*hpsBlur=*/true };
    }
}

// Reads the GPU name once. Devices without KGSL (Mali) are not adjusted.
inline const GpuQuirks& ThisGpuQuirks()
{
    static const GpuQuirks quirks = [] {
        char name[64] = {};
        const int fd = open("/sys/class/kgsl/kgsl-3d0/gpu_model", O_RDONLY | O_CLOEXEC);
        if (fd < 0) return QuirksForGpu(GpuModel::Other);
        const ssize_t n = read(fd, name, sizeof(name) - 1);
        close(fd);
        return n > 0 ? QuirksForGpu(ParseKgslGpuModel(name)) : QuirksForGpu(GpuModel::Other);
    }();
    return quirks;
}
