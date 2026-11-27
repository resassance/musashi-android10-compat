#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include <android/log.h>
#include <log/log_id.h>

struct xlog_record {
    const char *tag_str;
    const char *fmt_str;
    int prio;
};

int __xlog_buf_printf(int buffer, const struct xlog_record *record, ...);

static struct {
    int minimum;
    int write_result;
    unsigned writes;
    int buffer;
    int priority;
    const char *tag;
    char message[1024];
} log_capture;
static volatile sig_atomic_t fatal_message_written;

int __android_log_is_loggable(int prio, const char *tag, int default_prio) {
    assert(tag != NULL);
    assert(default_prio == ANDROID_LOG_DEBUG);
    return prio >= (log_capture.minimum ? log_capture.minimum : default_prio);
}

int __android_log_buf_write(int buffer, int priority, const char *tag, const char *text) {
    log_capture.writes++;
    log_capture.buffer = buffer;
    log_capture.priority = priority;
    log_capture.tag = tag;
    assert(strlen(text) < sizeof(log_capture.message));
    strcpy(log_capture.message, text);
    if (buffer == LOG_ID_CRASH && priority == ANDROID_LOG_FATAL && strcmp(text, "fatal") == 0) {
        fatal_message_written = 1;
    }
    return log_capture.write_result;
}

static void test_forwards_radio_message_and_result(void) {
    const struct xlog_record record = {"RIL", "%s %d %lld %.2f", ANDROID_LOG_INFO};
    log_capture.write_result = 28;
    assert(__xlog_buf_printf(LOG_ID_RADIO, &record, "modem", -5, 4294967296LL, 1.25) == 28);
    assert(log_capture.writes == 1);
    assert(log_capture.buffer == LOG_ID_RADIO);
    assert(log_capture.priority == ANDROID_LOG_INFO);
    assert(strcmp(log_capture.tag, "RIL") == 0);
    assert(strcmp(log_capture.message, "modem -5 4294967296 1.25") == 0);
}

static void test_truncates_and_preserves_write_error(void) {
    const struct xlog_record record = {NULL, "%s", ANDROID_LOG_DEBUG};
    char long_message[1201];
    memset(long_message, 'x', sizeof(long_message) - 1);
    long_message[sizeof(long_message) - 1] = '\0';
    log_capture.write_result = -EIO;
    assert(__xlog_buf_printf(LOG_ID_SYSTEM, &record, long_message) == -EIO);
    assert(log_capture.buffer == LOG_ID_SYSTEM);
    assert(strcmp(log_capture.tag, "") == 0);
    assert(strlen(log_capture.message) == 1023);
    assert(strspn(log_capture.message, "x") == 1023);
}

static void test_filters_and_rejects_invalid_inputs(void) {
    const struct xlog_record verbose = {"HWC", "trace", ANDROID_LOG_VERBOSE};
    const struct xlog_record invalid = {"HWC", NULL, ANDROID_LOG_WARN};
    const unsigned writes = log_capture.writes;
    assert(__xlog_buf_printf(LOG_ID_MAIN, &verbose) == -1);
    assert(__xlog_buf_printf(LOG_ID_SECURITY, &verbose) == -EINVAL);
    assert(__xlog_buf_printf(-1, &verbose) == -EINVAL);
    assert(__xlog_buf_printf(LOG_ID_MAIN, NULL) == -EINVAL);
    assert(__xlog_buf_printf(LOG_ID_MAIN, &invalid) == -EINVAL);
    assert(log_capture.writes == writes);
    log_capture.minimum = ANDROID_LOG_VERBOSE;
    assert(__xlog_buf_printf(LOG_ID_MAIN, &verbose) == log_capture.write_result);
    assert(log_capture.writes == writes + 1);
}

static void check_fatal_write(int signal_number) {
    _exit(signal_number == SIGABRT && fatal_message_written ? 0 : 1);
}

static void test_aborts_after_writing_fatal_message(void) {
    const struct xlog_record fatal = {"HWC", "fatal", ANDROID_LOG_FATAL};
    const pid_t child = fork();
    int status;
    assert(child >= 0);
    if (child == 0) {
        if (signal(SIGABRT, check_fatal_write) == SIG_ERR) _exit(2);
        __xlog_buf_printf(LOG_ID_CRASH, &fatal);
        _exit(3);
    }
    assert(waitpid(child, &status, 0) == child);
    assert(WIFEXITED(status));
    assert(WEXITSTATUS(status) == 0);
}

int main(void) {
    test_forwards_radio_message_and_result();
    test_truncates_and_preserves_write_error();
    test_filters_and_rejects_invalid_inputs();
    test_aborts_after_writing_fatal_message();
    puts("xlog ABI and forwarding tests passed");
    return 0;
}
