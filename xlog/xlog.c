#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include <android/log.h>
#include <log/log_id.h>

struct xlog_record {
    const char *tag_str;
    const char *fmt_str;
    int prio;
};

int __android_log_is_loggable(int prio, const char *tag, int default_prio);

__attribute__((visibility("default")))
int __xlog_buf_printf(int buffer, const struct xlog_record *record, ...) {
    if (buffer != LOG_ID_MAIN && buffer != LOG_ID_RADIO && buffer != LOG_ID_SYSTEM &&
        buffer != LOG_ID_CRASH) {
        return -EINVAL;
    }
    if (!record || !record->fmt_str) {
        return -EINVAL;
    }

    const char *tag = record->tag_str ? record->tag_str : "";
    const int priority = record->prio;
    if (!__android_log_is_loggable(priority, tag, ANDROID_LOG_DEBUG)) {
        return -1;
    }

    char message[1024];
    va_list args;
    va_start(args, record);
    const int length = vsnprintf(message, sizeof(message), record->fmt_str, args);
    va_end(args);
    if (length < 0) {
        return length;
    }

    const int result = __android_log_buf_write(buffer, priority, tag, message);
    if (priority == ANDROID_LOG_FATAL) {
        abort();
    }
    return result;
}
