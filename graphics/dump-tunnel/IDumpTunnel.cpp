#include "IDumpTunnel.h"

#include <binder/Parcel.h>

namespace android {
class BpDumpTunnel final : public BpInterface<IDumpTunnel> {
public:
    explicit BpDumpTunnel(const sp<IBinder>& endpoint) : BpInterface(endpoint) {}

    status_t kickDump(String8& text, const char* label) override {
        if (label == nullptr) return BAD_VALUE;

        Parcel data;
        status_t status = data.writeInterfaceToken(IDumpTunnel::descriptor);
        if (status != NO_ERROR) return status;
        status = data.writeString8(text);
        if (status != NO_ERROR) return status;
        status = data.writeCString(label);
        if (status != NO_ERROR) return status;

        Parcel reply;
        status = remote()->transact(IBinder::FIRST_CALL_TRANSACTION, data, &reply);
        if (status != NO_ERROR) return status;

        String8 updatedText;
        status = reply.readString8(&updatedText);
        if (status != NO_ERROR) return status;
        int32_t methodStatus;
        status = reply.readInt32(&methodStatus);
        if (status != NO_ERROR) return status;

        text = updatedText;
        return methodStatus;
    }
};

IMPLEMENT_META_INTERFACE(DumpTunnel, "DumpTunnel");
}
