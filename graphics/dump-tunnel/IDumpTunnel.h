#pragma once

#include <binder/IInterface.h>
#include <utils/String8.h>

namespace android {
class IDumpTunnel : public IInterface {
    DECLARE_META_INTERFACE(DumpTunnel);

public:
    virtual status_t kickDump(String8& text, const char* label) = 0;
};
}
