#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <utils/StrongPointer.h>

namespace android {
using String16 = std::u16string;
using status_t = int32_t;
template <class T> using Vector = std::vector<T>;

constexpr status_t NO_ERROR = 0;
constexpr status_t PERMISSION_DENIED = -1;
constexpr status_t DEAD_OBJECT = -32;

class RefBase {
public:
    virtual ~RefBase() = default;
    void incStrong(const void*) const { ++references_; }
    void decStrong(const void*) const {
        if (--references_ == 0) delete this;
    }

private:
    mutable unsigned references_ = 0;
};

class IBinder : public virtual RefBase {};

class IInterface : public virtual RefBase {
public:
    static sp<IBinder> asBinder(const IInterface* interface) {
        return interface ? const_cast<IInterface*>(interface)->onAsBinder() : nullptr;
    }

protected:
    virtual IBinder* onAsBinder() = 0;
};

class IServiceManager : public IInterface {
public:
    static constexpr int DUMP_FLAG_PRIORITY_DEFAULT = 8;
    static constexpr int DUMP_FLAG_PRIORITY_ALL = 15;
    virtual const String16& getInterfaceDescriptor() const = 0;
    virtual sp<IBinder> getService(const String16&) const = 0;
    virtual sp<IBinder> checkService(const String16&) const = 0;
    virtual status_t addService(const String16&, const sp<IBinder>&, bool, int) = 0;
    virtual Vector<String16> listServices(int) = 0;
};

sp<IServiceManager> defaultServiceManager();
}
