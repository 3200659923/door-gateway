#ifndef __ADMIN_H
#define __ADMIN_H

int admin_init(const char *path);
int admin_verify(const char *pwd);                                  /* 1 正确 0 错误 */
int admin_change_pwd(const char *old_pwd, const char *new_pwd);    /* 修改密码 */
int admin_whitelist_add(const char *pwd, const char *id, const char *name); /* 验证后改白名单并留痕 */

#endif
