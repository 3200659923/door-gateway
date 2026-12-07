#include <stdio.h>
#include <string.h>
#include "whitelist.h"

static wl_item_t s_items[WL_MAX];
static int s_count = 0;
static char s_path[128];
static char s_line[128];

/* 全量写回：id name pwd */
static int whitelist_save(void)
{
    FILE *fp;
    int i;

    fp = fopen(s_path, "w");
    if (!fp) return -1;
    for (i = 0; i < s_count; i++)
        fprintf(fp, "%s %s %s\n", s_items[i].id, s_items[i].name,
                s_items[i].pwd);
    fclose(fp);
    return 0;
}

int whitelist_init(const char *path)
{
    FILE *fp;
    char id[WL_ID_LEN], name[WL_NAME_LEN], pwd[WL_PWD_LEN];

    snprintf(s_path, sizeof(s_path), "%s", path);
    s_count = 0;

    fp = fopen(path, "r");
    if (!fp) {                       /* 文件不存在，建空表 */
        fp = fopen(path, "w");
        if (fp) fclose(fp);
        return 0;
    }

    /* 逐行读，兼容旧两列格式（缺密码时用默认值） */
    while (s_count < WL_MAX && fgets(s_line, sizeof(s_line), fp)) {
        int n;
        id[0] = name[0] = pwd[0] = '\0';
        n = sscanf(s_line, "%31s %31s %31s", id, name, pwd);
        if (n < 2) continue;             /* 空行/注释行跳过 */

        snprintf(s_items[s_count].id, WL_ID_LEN, "%s", id);
        snprintf(s_items[s_count].name, WL_NAME_LEN, "%s", name);
        if (n >= 3 && pwd[0])
            snprintf(s_items[s_count].pwd, WL_PWD_LEN, "%s", pwd);
        else
            snprintf(s_items[s_count].pwd, WL_PWD_LEN, "%s", WL_DEFAULT_PWD);
        s_count++;
    }
    fclose(fp);
    return 0;
}

int whitelist_check(const char *id)
{
    int i;
    for (i = 0; i < s_count; i++)
        if (strcmp(s_items[i].id, id) == 0)
            return 1;
    return 0;
}

int whitelist_verify(const char *id, const char *pwd)
{
    int i;
    if (!id || !pwd) return 0;
    for (i = 0; i < s_count; i++) {
        if (strcmp(s_items[i].id, id) != 0) continue;
        if (strcmp(s_items[i].pwd, pwd) == 0) return 1;
        return 0;                    /* 工号存在但密码错 */
    }
    return 0;
}

const char *whitelist_name(const char *id)
{
    int i;
    for (i = 0; i < s_count; i++)
        if (strcmp(s_items[i].id, id) == 0)
            return s_items[i].name;
    return NULL;
}

int whitelist_add(const char *id, const char *name)
{
    return whitelist_add_full(id, name, WL_DEFAULT_PWD);
}

int whitelist_add_full(const char *id, const char *name, const char *pwd)
{
    if (!id || !name) return -1;
    if (whitelist_check(id)) return 0;      /* 已存在，幂等 */
    if (s_count >= WL_MAX) return -1;

    snprintf(s_items[s_count].id, WL_ID_LEN, "%s", id);
    snprintf(s_items[s_count].name, WL_NAME_LEN, "%s", name);
    snprintf(s_items[s_count].pwd, WL_PWD_LEN, "%s",
             (pwd && pwd[0]) ? pwd : WL_DEFAULT_PWD);
    s_count++;

    return whitelist_save();
}

int whitelist_delete(const char *id)
{
    int i, found = -1;

    for (i = 0; i < s_count; i++) {
        if (strcmp(s_items[i].id, id) == 0) { found = i; break; }
    }
    if (found < 0) return -1;

    /* 后面的元素前移覆盖 */
    for (i = found; i < s_count - 1; i++)
        s_items[i] = s_items[i + 1];
    s_count--;

    return whitelist_save();
}

int whitelist_count(void)
{
    return s_count;
}

int whitelist_set_pwd(const char *id, const char *new_pwd)
{
    int i;

    if (!id || !new_pwd || !new_pwd[0]) return -1;
    for (i = 0; i < s_count; i++) {
        if (strcmp(s_items[i].id, id) == 0) {
            snprintf(s_items[i].pwd, WL_PWD_LEN, "%s", new_pwd);
            return whitelist_save();
        }
    }
    return -1;
}

void whitelist_dump(void)
{
    int i;
    printf("==== 白名单（共 %d 条）====\n", s_count);
    for (i = 0; i < s_count; i++)
        printf("%-10s %-8s %s\n", s_items[i].id, s_items[i].name,
               s_items[i].pwd);
}

const wl_item_t *whitelist_get(int index)
{
    if (index < 0 || index >= s_count) return NULL;
    return &s_items[index];
}
