#pragma once

#include <cstdint>

#include <utils/StrongPointer.h>
#include <utils/String8.h>

namespace android {
using status_t = int32_t;
constexpr status_t NO_ERROR = 0;
constexpr status_t BAD_VALUE = -22;
constexpr status_t NOT_ENOUGH_DATA = -61;
constexpr status_t DEAD_OBJECT = -32;

class Parcel;
class IInterface;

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

class IBinder : public virtual RefBase {
public:
    static constexpr uint32_t FIRST_CALL_TRANSACTION = 1;
    virtual sp<IInterface> queryLocalInterface(const String16&) { return {}; }
    virtual status_t transact(uint32_t, const Parcel&, Parcel*, uint32_t flags = 0) = 0;
};

class IInterface : public virtual RefBase {
protected:
    virtual IBinder* onAsBinder() = 0;
};

template <typename Interface>
class BpInterface : public Interface {
public:
    explicit BpInterface(const sp<IBinder>& binder) : binder_(binder) {}

protected:
    IBinder* remote() const { return binder_.get(); }
    IBinder* onAsBinder() override { return remote(); }

private:
    sp<IBinder> binder_;
};
}

#define DECLARE_META_INTERFACE(Name)                                           \
public:                                                                       \
    static const ::android::String16 descriptor;                               \
    static ::android::sp<I##Name> asInterface(const ::android::sp<IBinder>&);    \
    virtual const ::android::String16& getInterfaceDescriptor() const;         \
    I##Name();                                                                 \
    virtual ~I##Name();

#define IMPLEMENT_META_INTERFACE(Name, Descriptor)                             \
    const ::android::String16 I##Name::descriptor(Descriptor);                  \
    const ::android::String16& I##Name::getInterfaceDescriptor() const {        \
        return descriptor;                                                     \
    }                                                                          \
    ::android::sp<I##Name> I##Name::asInterface(const ::android::sp<IBinder>& b) { \
        if (!b) return {};                                                      \
        ::android::sp<IInterface> local = b->queryLocalInterface(descriptor);    \
        if (local) return static_cast<I##Name*>(local.get());                    \
        return new Bp##Name(b);                                                 \
    }                                                                          \
    I##Name::I##Name() = default;                                                \
    I##Name::~I##Name() = default;
