#ifndef __WHITELIST_H
#define __WHITELIST_H

#define WL_ID_LEN    32
#define WL_NAME_LEN  32
#define WL_PWD_LEN   32
#define WL_MAX       100
#define WL_DEFAULT_PWD "123456"     /* 旧数据/未设密码时的默认开门密码 */

typedef struct {
    char id[WL_ID_LEN];      /* 工号/卡号 */
    char name[WL_NAME_LEN];  /* 姓名 */
    char pwd[WL_PWD_LEN];    /* 开门密码 */
} wl_item_t;

int  whitelist_init(const char *path);
int  whitelist_check(const char *id);             /* 1=在名单 0=不在 */
/* 工号 + 密码双验证：1=通过 0=不通过 */
int  whitelist_verify(const char *id, const char *pwd);
const char *whitelist_name(const char *id);
/* 旧接口：密码取默认值 WL_DEFAULT_PWD */
int  whitelist_add(const char *id, const char *name);
/* 带密码入库 */
int  whitelist_add_full(const char *id, const char *name, const char *pwd);
int  whitelist_delete(const char *id);   /* 按工号删除，成功0失败-1 */
/* 修改某工号的开门密码，成功0，工号不存在/参数非法返回 -1 */
int  whitelist_set_pwd(const char *id, const char *new_pwd);
int  whitelist_count(void);
void whitelist_dump(void);
/* 按索引取一条白名单，越界返回 NULL */
const wl_item_t *whitelist_get(int index);

#endif
