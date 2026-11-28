#include <cassert>

#include <binder/Parcel.h>

#include "IDumpTunnel.h"

namespace android {
namespace {
class LocalTunnel final : public IDumpTunnel, public IBinder {
public:
    sp<IInterface> queryLocalInterface(const String16& token) override {
        assert(token == "DumpTunnel");
        return this;
    }

    status_t kickDump(String8&, const char*) override { return NO_ERROR; }

    status_t transact(uint32_t, const Parcel&, Parcel*, uint32_t) override {
        assert(false);
        return BAD_VALUE;
    }

private:
    IBinder* onAsBinder() override { return this; }
};

class RemoteTunnel final : public IBinder {
public:
    status_t transportStatus = NO_ERROR;
    status_t methodStatus = NO_ERROR;
    bool writeMethodStatus = true;
    unsigned calls = 0;

    status_t transact(uint32_t code, const Parcel& data, Parcel* reply, uint32_t flags) override {
        ++calls;
        assert(code == FIRST_CALL_TRANSACTION && flags == 0);
        assert(data.fields.size() == 3);
        assert(data.fields[0].type == Parcel::Type::Token && data.fields[0].text == "DumpTunnel");
        assert(data.fields[1].type == Parcel::Type::Text && data.fields[1].text == "original");
        assert(data.fields[2].type == Parcel::Type::Label && data.fields[2].text == "fixture");
        if (transportStatus != NO_ERROR) return transportStatus;
        reply->writeString8("result");
        if (writeMethodStatus) reply->writeInt32(methodStatus);
        return NO_ERROR;
    }
};

void factory_preserves_local_interface_identity() {
    assert(!IDumpTunnel::asInterface({}));
    const sp<LocalTunnel> local = new LocalTunnel;
    assert(IDumpTunnel::asInterface(local).get() == static_cast<IDumpTunnel*>(local.get()));
}

void proxy_preserves_successful_reply_text_and_method_status() {
    const sp<RemoteTunnel> remote = new RemoteTunnel;
    const auto tunnel = IDumpTunnel::asInterface(remote);
    remote->methodStatus = -52;
    String8 text = "original";
    assert(tunnel->kickDump(text, "fixture") == -52);
    assert(text == "result" && remote->calls == 1);
}

void failures_leave_the_caller_text_intact() {
    const sp<RemoteTunnel> remote = new RemoteTunnel;
    const auto tunnel = IDumpTunnel::asInterface(remote);
    String8 text = "original";
    assert(tunnel->kickDump(text, nullptr) == BAD_VALUE);
    assert(text == "original" && remote->calls == 0);

    remote->transportStatus = DEAD_OBJECT;
    assert(tunnel->kickDump(text, "fixture") == DEAD_OBJECT);
    assert(text == "original" && remote->calls == 1);

    remote->transportStatus = NO_ERROR;
    remote->writeMethodStatus = false;
    assert(tunnel->kickDump(text, "fixture") == NOT_ENOUGH_DATA);
    assert(text == "original" && remote->calls == 2);
}
}
}

int main() {
    android::factory_preserves_local_interface_identity();
    android::proxy_preserves_successful_reply_text_and_method_status();
    android::failures_leave_the_caller_text_intact();
}
