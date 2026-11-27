struct native_handle {};

struct android_ycbcr {
    void* y;
    void* cb;
    void* cr;
    __SIZE_TYPE__ ystride;
    __SIZE_TYPE__ cstride;
    __SIZE_TYPE__ chroma_step;
    unsigned int reserved[8];
};

namespace android {

struct Rect {
    int left;
    int top;
    int right;
    int bottom;
};

class GraphicBufferMapper {
public:
    int lock(const native_handle* handle, int usage, const Rect& bounds, void** address);
    int lock(const native_handle* handle, unsigned int usage, const Rect& bounds, void** address,
             int* bytes_per_pixel, int* bytes_per_stride);
    int lockYCbCr(const native_handle* handle, int usage, const Rect& bounds, android_ycbcr* data);
    int lockYCbCr(const native_handle* handle, unsigned int usage, const Rect& bounds,
                  android_ycbcr* data);
};

}

namespace {

android::GraphicBufferMapper mapper;
native_handle handle;
android::Rect bounds{3, 7, 480, 800};
unsigned char pixel;
unsigned char chroma_blue;
unsigned char chroma_red;
unsigned int expected_usage;
int result;
int call_count;
android_ycbcr planes{};

}

int android::GraphicBufferMapper::lock(const native_handle* passed_handle, unsigned int usage,
                                       const Rect& passed_bounds, void** address,
                                       int* bytes_per_pixel, int* bytes_per_stride) {
    ++call_count;
    if (this != &mapper || passed_handle != &handle || usage != expected_usage ||
        &passed_bounds != &bounds || bytes_per_pixel != nullptr || bytes_per_stride != nullptr) {
        return -100;
    }
    if (result == 0) {
        *address = &pixel;
    }
    return result;
}

int android::GraphicBufferMapper::lockYCbCr(const native_handle* passed_handle, unsigned int usage,
                                            const Rect& passed_bounds, android_ycbcr* data) {
    ++call_count;
    if (this != &mapper || passed_handle != &handle || usage != expected_usage ||
        &passed_bounds != &bounds || data != &planes) {
        return -100;
    }
    if (result == 0) {
        *data = {&pixel, &chroma_blue, &chroma_red, 480, 240, 2, {}};
    }
    return result;
}

extern "C" int main() {
    expected_usage = 0x80000013u;
    void* address = nullptr;
    if (mapper.lock(&handle, -2147483629, bounds, &address) != 0 || address != &pixel ||
        call_count != 1) {
        return 1;
    }

    expected_usage = 0x13u;
    result = -22;
    address = &handle;
    if (mapper.lock(&handle, 0x13, bounds, &address) != -22 || address != &handle ||
        call_count != 2) {
        return 2;
    }

    expected_usage = 0xffffffffu;
    result = 0;
    if (mapper.lockYCbCr(&handle, -1, bounds, &planes) != 0 || planes.y != &pixel ||
        planes.cb != &chroma_blue || planes.cr != &chroma_red || planes.ystride != 480 ||
        planes.cstride != 240 || planes.chroma_step != 2 || call_count != 3) {
        return 3;
    }

    result = -19;
    planes.cb = nullptr;
    if (mapper.lockYCbCr(&handle, -1, bounds, &planes) != -19 || planes.cb != nullptr ||
        call_count != 4) {
        return 4;
    }
    return 0;
}
