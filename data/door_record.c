#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "door_record.h"

#define REC_PATH  "records.txt"   /* 记录落盘文件，重启不丢 */

static door_record_t *s_head = NULL;
static door_record_t *s_tail = NULL;
static int s_count = 0;

/* 追加一条到文件（文本行：时间戳 人员 方式 结果） */
static void record_append_file(const door_record_t *r)
{
    FILE *fp = fopen(REC_PATH, "a");
    if (!fp) return;
    fprintf(fp, "%ld %s %s %d\n",
            (long)r->ts, r->user, r->way, r->result);
    fclose(fp);
}

void door_record_init(void)
{
    FILE *fp;
    long ts;
    int res;
    char user[DOOR_NAME_LEN];
    char way[DOOR_WAY_LEN];

    s_head = s_tail = NULL;
    s_count = 0;

    fp = fopen(REC_PATH, "r");
    if (!fp) {                        /* 首次运行：建空文件 */
        fp = fopen(REC_PATH, "w");
        if (fp) fclose(fp);
        return;
    }

    /* 从文件恢复历史记录，保持原有先后顺序 */
    while (s_count < 1000 &&
           fscanf(fp, "%ld %31s %15s %d", &ts, user, way, &res) == 4) {
        door_record_t *node = malloc(sizeof(door_record_t));
        if (!node) break;
        node->ts = (time_t)ts;
        snprintf(node->user, sizeof(node->user), "%s", user);
        snprintf(node->way,  sizeof(node->way),  "%s", way);
        node->result = res;
        node->next = NULL;

        if (s_tail) s_tail->next = node;
        else        s_head = node;
        s_tail = node;
        s_count++;
    }
    fclose(fp);

    printf("[REC] 从 %s 恢复记录 %d 条\n", REC_PATH, s_count);
}

int door_record_add(const char *user, const char *way, int result)
{
    door_record_t *node = malloc(sizeof(door_record_t));
    if (!node) return -1;

    node->ts = time(NULL);
    snprintf(node->user, sizeof(node->user), "%s", user);
    snprintf(node->way,  sizeof(node->way),  "%s", way);
    node->result = result;
    node->next = NULL;

    if (s_tail) s_tail->next = node;
    else        s_head = node;
    s_tail = node;
    s_count++;

    record_append_file(node);        /* 立即落盘 */
    return 0;
}

int door_record_count(void)
{
    return s_count;
}

void door_record_dump(void)
{
    door_record_t *p;
    struct tm tm;
    char tbuf[32];

    printf("==== 开门记录（共 %d 条）====\n", s_count);
    for (p = s_head; p; p = p->next) {
        localtime_r(&p->ts, &tm);
        strftime(tbuf, sizeof(tbuf), "%Y-%m-%d %H:%M:%S", &tm);
        printf("%s | %-8s | %-6s | %s\n",
               tbuf, p->user, p->way,
               p->result == RES_SUCCESS ? "成功" :
               p->result == RES_DENIED  ? "拒绝" :
               p->result == RES_TIMEOUT ? "超时告警" : "尾随异常");
    }
}
const door_record_t *door_record_head(void)
{
    return s_head;
}

/* 清空全部记录：释放链表 + 清空落盘文件 */
int door_record_clear(void)
{
    door_record_t *p = s_head, *n;
    FILE *fp;

    while (p) {
        n = p->next;
        free(p);
        p = n;
    }
    s_head = s_tail = NULL;
    s_count = 0;

    fp = fopen(REC_PATH, "w");        /* 保留文件，只清内容 */
    if (!fp) return -1;
    fclose(fp);

    printf("[REC] 记录已清空\n");
    return 0;
}
