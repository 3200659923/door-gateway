#include <stdio.h>
#include <stdarg.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "door_log.h"

#define LOG_DIR   "logs"

int door_log_init(void)
{
    mkdir(LOG_DIR, 0755);   /* 已存在也不报错 */
    return 0;
}

void door_log_write(const char *fmt, ...)
{
    time_t now = time(NULL);
    struct tm tm;
    char path[128];
    char body[256];
    va_list ap;
    FILE *fp;

    localtime_r(&now, &tm);
    snprintf(path, sizeof(path),
             LOG_DIR "/door_%04d-%02d-%02d.log",
             tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday);

    va_start(ap, fmt);
    vsnprintf(body, sizeof(body), fmt, ap);
    va_end(ap);

    fp = fopen(path, "a");
    if (!fp) return;
    fprintf(fp, "[%04d-%02d-%02d %02d:%02d:%02d] %s\n",
            tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
            tm.tm_hour, tm.tm_min, tm.tm_sec, body);
    fclose(fp);
}
