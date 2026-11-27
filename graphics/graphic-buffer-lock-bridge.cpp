struct native_handle;
struct android_ycbcr;

namespace android {
class GraphicBufferMapper;
class Rect;
}

static_assert(sizeof(int) == 4 && sizeof(unsigned int) == 4,
              "Gralloc usage flags require 32-bit integers");

extern "C" int lock_android10(android::GraphicBufferMapper* mapper,
                              const native_handle* handle, unsigned int usage,
                              const android::Rect& bounds, void** address,
                              int* bytes_per_pixel, int* bytes_per_stride)
    __asm__("_ZN7android19GraphicBufferMapper4lockEPK13native_handlejRKNS_4RectEPPvPiS9_");

extern "C" __attribute__((visibility("default"))) int lock_legacy(
    android::GraphicBufferMapper* mapper, const native_handle* handle, int usage,
    const android::Rect& bounds, void** address)
    __asm__("_ZN7android19GraphicBufferMapper4lockEPK13native_handleiRKNS_4RectEPPv");

extern "C" int lock_legacy(android::GraphicBufferMapper* mapper, const native_handle* handle,
                           int usage, const android::Rect& bounds, void** address) {
    return lock_android10(mapper, handle, static_cast<unsigned int>(usage), bounds, address,
                          nullptr, nullptr);
}

extern "C" int lock_ycbcr_android10(android::GraphicBufferMapper* mapper,
                                    const native_handle* handle, unsigned int usage,
                                    const android::Rect& bounds, android_ycbcr* data)
    __asm__("_ZN7android19GraphicBufferMapper9lockYCbCrEPK13native_handlejRKNS_4RectEP13android_ycbcr");

extern "C" __attribute__((visibility("default"))) int lock_ycbcr_legacy(
    android::GraphicBufferMapper* mapper, const native_handle* handle, int usage,
    const android::Rect& bounds, android_ycbcr* data)
    __asm__("_ZN7android19GraphicBufferMapper9lockYCbCrEPK13native_handleiRKNS_4RectEP13android_ycbcr");

extern "C" int lock_ycbcr_legacy(android::GraphicBufferMapper* mapper,
                                 const native_handle* handle, int usage,
                                 const android::Rect& bounds, android_ycbcr* data) {
    return lock_ycbcr_android10(mapper, handle, static_cast<unsigned int>(usage), bounds, data);
}
