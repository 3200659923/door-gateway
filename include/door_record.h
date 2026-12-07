#ifndef __DOOR_RECORD_H
#define __DOOR_RECORD_H

#include <time.h>

#define DOOR_NAME_LEN  32
#define DOOR_WAY_LEN   16

typedef enum {
    RES_SUCCESS = 0,   /* 成功 */
    RES_DENIED,        /* 拒绝 */
    RES_TIMEOUT,       /* 超时告警 */
    RES_TAILGATE       /* 防尾随：同人短时间重复开门 */
} door_result_t;

typedef struct door_record {
    time_t ts;                         /* 时间 */
    char   user[DOOR_NAME_LEN];        /* 人员 */
    char   way[DOOR_WAY_LEN];          /* 方式 */
    int    result;                     /* 结果 */
    struct door_record *next;
} door_record_t;

void door_record_init(void);
int  door_record_add(const char *user, const char *way, int result);
int  door_record_count(void);
void door_record_dump(void);
/* 返回记录链表头，UI 用 ->next 遍历 */
const door_record_t *door_record_head(void);
/* 清空全部记录（内存+文件），成功返回 0 */
int  door_record_clear(void);
#endif
