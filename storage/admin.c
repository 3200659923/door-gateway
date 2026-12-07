#include <stdio.h>
#include <string.h>
#include "admin.h"
#include "door_log.h"
#include "whitelist.h"

#define DEFAULT_ADMIN_PWD  "123456"
#define PWD_LEN            32

static char s_pwd[PWD_LEN];
static char s_path[128];

int admin_init(const char *path)
{
    FILE *fp;

    snprintf(s_path, sizeof(s_path), "%s", path);
    fp = fopen(path, "r");
    if (!fp) {                              /* 首次运行：用默认密码并落盘 */
        snprintf(s_pwd, sizeof(s_pwd), "%s", DEFAULT_ADMIN_PWD);
        fp = fopen(path, "w");
        if (fp) { fprintf(fp, "%s\n", s_pwd); fclose(fp); }
        door_log_write("管理密码初始化：使用默认密码 123456");
        return 0;
    }
    if (fscanf(fp, "%31s", s_pwd) != 1)
        snprintf(s_pwd, sizeof(s_pwd), "%s", DEFAULT_ADMIN_PWD);
    fclose(fp);
    return 0;
}

int admin_verify(const char *pwd)
{
    return (pwd && strcmp(s_pwd, pwd) == 0) ? 1 : 0;
}

int admin_change_pwd(const char *old_pwd, const char *new_pwd)
{
    FILE *fp;

    if (!admin_verify(old_pwd)) {
        door_log_write("修改管理密码失败：旧密码错误");
        return -1;
    }
    if (!new_pwd || strlen(new_pwd) < 6 || strlen(new_pwd) >= PWD_LEN) {
        door_log_write("修改管理密码失败：新密码不足 6 位或超过最大长度");
        return -1;
    }
    snprintf(s_pwd, sizeof(s_pwd), "%s", new_pwd);
    fp = fopen(s_path, "w");
    if (!fp) return -1;
    fprintf(fp, "%s\n", s_pwd);
    fclose(fp);
    door_log_write("管理密码已修改，操作人=管理员");
    return 0;
}

int admin_whitelist_add(const char *pwd, const char *id, const char *name)
{
    if (!admin_verify(pwd)) {
        door_log_write("白名单变更被拒：管理员密码错误，目标工号=%s", id);
        return -1;
    }
    if (whitelist_add(id, name) != 0) {
        door_log_write("白名单变更失败：工号=%s", id);
        return -1;
    }
    door_log_write("白名单变更留痕：操作人=管理员 动作=新增 工号=%s 姓名=%s", id, name);
    return 0;
}
