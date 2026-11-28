#pragma once

#include <vector>

#include <binder/IInterface.h>

namespace android {
class Parcel {
public:
    enum class Type { Token, Text, Label, Status };
    struct Field {
        Type type;
        String8 text;
        int32_t number;
    };

    status_t writeInterfaceToken(const String16& token) { return append(Type::Token, token); }
    status_t writeString8(const String8& text) { return append(Type::Text, text); }
    status_t writeCString(const char* label) { return append(Type::Label, label); }
    status_t writeInt32(int32_t status) {
        fields.push_back({Type::Status, {}, status});
        return NO_ERROR;
    }

    status_t readString8(String8* text) const {
        if (index_ == fields.size() || fields[index_].type != Type::Text) return NOT_ENOUGH_DATA;
        *text = fields[index_++].text;
        return NO_ERROR;
    }

    status_t readInt32(int32_t* status) const {
        if (index_ == fields.size() || fields[index_].type != Type::Status) return NOT_ENOUGH_DATA;
        *status = fields[index_++].number;
        return NO_ERROR;
    }

    std::vector<Field> fields;

private:
    status_t append(Type type, const String8& text) {
        fields.push_back({type, text, 0});
        return NO_ERROR;
    }

    mutable size_t index_ = 0;
};
}
