#include "ServiceManagerCompat.h"

namespace android::musashi {
namespace {
class ManagerAdapter final : public LegacyServiceManager {
public:
    explicit ManagerAdapter(const sp<IServiceManager>& manager)
        : manager_(manager), binder_(IInterface::asBinder(manager.get())) {}

    const String16& getInterfaceDescriptor() const override {
        return manager_->getInterfaceDescriptor();
    }

    sp<IBinder> getService(const String16& name) const override {
        return manager_->getService(name);
    }

    sp<IBinder> checkService(const String16& name) const override {
        return manager_->checkService(name);
    }

    status_t addService(const String16& name, const sp<IBinder>& service,
                        bool allowIsolated) override {
        return manager_->addService(name, service, allowIsolated,
                                    IServiceManager::DUMP_FLAG_PRIORITY_DEFAULT);
    }

    Vector<String16> listServices() override {
        return manager_->listServices(IServiceManager::DUMP_FLAG_PRIORITY_ALL);
    }

private:
    IBinder* onAsBinder() override { return binder_.get(); }

    const sp<IServiceManager> manager_;
    const sp<IBinder> binder_;
};
}

sp<LegacyServiceManager> legacyDefaultServiceManager() {
    const auto manager = defaultServiceManager();
    return manager ? new ManagerAdapter(manager) : nullptr;
}
}
