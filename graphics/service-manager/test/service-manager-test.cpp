#include <cassert>

#include "ServiceManagerCompat.h"

namespace android {
namespace {
IServiceManager* systemManager = nullptr;

class TestManager final : public IServiceManager {
public:
    const sp<IBinder> managerBinder = new IBinder;
    const sp<IBinder> serviceBinder = new IBinder;
    status_t result = PERMISSION_DENIED;
    bool allowIsolated = false;
    unsigned registrations = 0;

    const String16& getInterfaceDescriptor() const override { return descriptor_; }

    sp<IBinder> getService(const String16& name) const override {
        return name == u"GuiExtService" ? serviceBinder : nullptr;
    }

    sp<IBinder> checkService(const String16& name) const override { return getService(name); }

    status_t addService(const String16& name, const sp<IBinder>& service,
                        bool isolated, int flags) override {
        assert(name == u"GuiExtService");
        assert(service.get() == serviceBinder.get());
        assert(flags == DUMP_FLAG_PRIORITY_DEFAULT);
        ++registrations;
        allowIsolated = isolated;
        return result;
    }

    Vector<String16> listServices(int flags) override {
        assert(flags == DUMP_FLAG_PRIORITY_ALL);
        return {u"GuiExtService"};
    }

private:
    IBinder* onAsBinder() override { return managerBinder.get(); }
    const String16 descriptor_ = u"android.os.IServiceManager";
};

void registration_preserves_identity_arguments_and_result() {
    const sp<TestManager> current = new TestManager;
    systemManager = current.get();
    const auto legacy = musashi::legacyDefaultServiceManager();

    assert(legacy->addService(u"GuiExtService", current->serviceBinder, true) == PERMISSION_DENIED);
    assert(current->registrations == 1 && current->allowIsolated);
    current->result = DEAD_OBJECT;
    assert(legacy->addService(u"GuiExtService", current->serviceBinder, false) == DEAD_OBJECT);
    assert(current->registrations == 2 && !current->allowIsolated);
    current->result = NO_ERROR;
    assert(legacy->addService(u"GuiExtService", current->serviceBinder, true) == NO_ERROR);
    assert(current->registrations == 3 && current->allowIsolated);

    assert(IInterface::asBinder(legacy.get()).get() == current->managerBinder.get());
    assert(legacy->getInterfaceDescriptor() == current->getInterfaceDescriptor());
    assert(legacy->getService(u"GuiExtService").get() == current->serviceBinder.get());
    assert(legacy->getService(u"missing") == nullptr);
    assert(legacy->checkService(u"GuiExtService").get() == current->serviceBinder.get());
    assert(legacy->listServices() == Vector<String16>{u"GuiExtService"});
    systemManager = nullptr;
}
}

sp<IServiceManager> defaultServiceManager() { return systemManager; }
}

int main() {
    assert(!android::musashi::legacyDefaultServiceManager());
    android::registration_preserves_identity_arguments_and_result();
}
