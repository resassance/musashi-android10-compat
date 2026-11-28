#pragma once

#include <binder/IServiceManager.h>

namespace android::musashi {
class LegacyServiceManager : public IInterface {
public:
    virtual const String16& getInterfaceDescriptor() const = 0;
    virtual sp<IBinder> getService(const String16& name) const = 0;
    virtual sp<IBinder> checkService(const String16& name) const = 0;
    virtual status_t addService(const String16& name, const sp<IBinder>& service,
                                bool allowIsolated) = 0;
    virtual Vector<String16> listServices() = 0;
};

__attribute__((visibility("default"))) sp<LegacyServiceManager> legacyDefaultServiceManager()
        __asm__("musashi_legacy_default_service_manager");
}
