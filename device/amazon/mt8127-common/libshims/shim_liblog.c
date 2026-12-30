#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include <log/log.h>

#define LOG_BUF_SIZE 1024

int lab126_log_write(int bufID, int prio, const char *tag, const char *fmt, ...) {
    va_list ap;
    char buf[LOG_BUF_SIZE];
    char new_tag[128];

    (void)bufID;
    (void)prio;

    if (!tag) {
        tag = "";
    }
    if (strncmp(tag, "Sensors", 7) == 0 || strncmp(tag, "qcom_se", 7) == 0) {
        return 0;
    }

    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    snprintf(new_tag, sizeof(new_tag), "AMZ-%s", tag);
    return __android_log_buf_write(LOG_ID_MAIN, ANDROID_LOG_DEBUG, new_tag, buf);
}

int __vitals_log_print(int bufID, int prio, const char *tag, const char *fmt, ...) {
    (void)bufID;
    (void)prio;
    (void)fmt;
    return __android_log_write(ANDROID_LOG_DEBUG, tag ? tag : "AMZ-vitals",
                               "__vitals_log_print stub");
}
