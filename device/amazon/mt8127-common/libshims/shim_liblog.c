#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include <log/log.h>

#define LOG_BUF_SIZE 1024

int lab126_log_write(int bufID, int prio, const char *tag, const char *fmt, ...) {
    va_list ap;
    char buf[LOG_BUF_SIZE];
    char new_tag[128];
    int android_prio;

    (void)bufID;

    if (!fmt) {
        return 0;
    }
    if (!tag) {
        tag = "";
    }

    /*
     * Some blobs (e.g. libbt-vendor.so) pass bitmask flags like 0x2004 in `prio`
     * instead of an Android log level; preserve valid Android levels and fall back
     * to ANDROID_LOG_DEBUG otherwise.
     */
    if (prio >= ANDROID_LOG_VERBOSE && prio <= ANDROID_LOG_FATAL) {
        android_prio = prio;
    } else {
        android_prio = ANDROID_LOG_DEBUG;
    }

    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    snprintf(new_tag, sizeof(new_tag), "AMZ-%s", tag);
    return __android_log_buf_write(LOG_ID_MAIN, android_prio, new_tag, buf);
}

int __vitals_log_print(int bufID, int prio, const char *tag, const char *fmt, ...) {
    (void)bufID;
    (void)prio;
    (void)fmt;
    return __android_log_write(ANDROID_LOG_DEBUG, tag ? tag : "AMZ-vitals",
                               "__vitals_log_print stub");
}
