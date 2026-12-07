#include <stdio.h>
#include <string.h>
#include <time.h>
#include "hal_led.h"
#include "door_lock.h"
#include "door_fsm.h"
#include "door_record.h"
#include "door_log.h"
#include "whitelist.h"

typedef enum {
    ST_LOCKED = 0,
    ST_UNLOCKED,
    ST_ALARM
} fsm_state_t;

/* door_fsm_tick 由 100ms 定时器调用：300 次 = 30 秒 */
#define ALARM_TICKS  300
#define TAILGATE_WINDOW 30   /* 防尾随：同人两次开门间隔下限（秒） */

static fsm_state_t s_state;
static int s_open_req;
static int s_force_open;       /* 1=跳过白名单校验（远程开门） */
static int s_alarm_evt;        /* 1=有新的超时告警待 UI 取走 */
static int s_timer;
static int s_blink;
static char s_pending_id[WL_ID_LEN];
static char s_pending_way[DOOR_WAY_LEN];
static char s_last_id[WL_ID_LEN];
static char s_last_name[WL_NAME_LEN];
static char s_prev_id[WL_ID_LEN];    /* 上次成功开门的工号（防尾随） */
static time_t s_prev_open_ts;        /* 上次成功开门的时间戳 */

void door_fsm_init(void)
{
    door_log_init();
    door_record_init();
    whitelist_init("whitelist.txt");
    if (whitelist_count() == 0) {
        whitelist_add("1001", "张三");
        whitelist_add("1002", "李四");
    }
    door_lock_init();
    door_close();
    s_state = ST_LOCKED;
    s_open_req = 0;
    s_force_open = 0;
    s_alarm_evt = 0;
    s_timer = 0;
    s_blink = 0;
    snprintf(s_pending_way, sizeof(s_pending_way), "%s", "网络");
    s_pending_id[0] = '\0';
    s_last_id[0] = '\0';
    s_last_name[0] = '\0';
    s_prev_id[0] = '\0';
    s_prev_open_ts = 0;
    printf("[FSM] 初始：已关锁，白名单 %d 条\n", whitelist_count());
    door_log_write("系统启动，进入关锁待机");
}

void door_fsm_request_open(const char *id)
{
    door_fsm_request_open_ex(id, "网络");
}

void door_fsm_request_open_ex(const char *id, const char *way)
{
    if (!id) return;
    snprintf(s_pending_id, sizeof(s_pending_id), "%s", id);
    snprintf(s_pending_way, sizeof(s_pending_way), "%s",
             (way && way[0]) ? way : "网络");
    s_open_req = 1;
}

void door_fsm_request_remote(const char *who)
{
    snprintf(s_pending_id, sizeof(s_pending_id), "%s", (who && who[0]) ? who : "REMOTE");
    snprintf(s_pending_way, sizeof(s_pending_way), "%s", "远程");
    s_force_open = 1;
    s_open_req = 1;
}

void door_fsm_request_close(void)
{
    door_sim_set_open(0);
    printf("[FSM] 远程关门请求 -> 模拟关门\n");
}

void door_fsm_on_touch(void)
{
    switch (s_state) {
    case ST_LOCKED:
        /* 用最近一次开门成功的工号重开；没有历史身份则忽略触摸 */
        if (s_last_id[0])
            door_fsm_request_open_ex(s_last_id, "触摸");
        else
            printf("[FSM] 触摸：尚无有效身份，忽略\n");
        break;
    case ST_UNLOCKED:
        door_sim_set_open(0);
        printf("[FSM] 触摸：模拟关门\n");
        break;
    case ST_ALARM:
        door_sim_set_open(0);
        printf("[FSM] 触摸：模拟关门，解除告警\n");
        break;
    }
}

void door_fsm_tick(void)
{
    door_lock_poll();          /* 收从机主动上报的门磁状态 */

    switch (s_state) {
    case ST_LOCKED: {
        const char *name;
        int was_force;
        if (!s_open_req) break;
        s_open_req = 0;

        if (!s_force_open && !whitelist_check(s_pending_id)) {
            s_force_open = 0;
            printf("[FSM] %s 不在白名单 -> 拒绝开门\n", s_pending_id);
            door_record_add(s_pending_id, s_pending_way, RES_DENIED);
            door_log_write("开门拒绝：工号=%s 方式=%s 原因=不在白名单",
                           s_pending_id, s_pending_way);
            break;
        }
        name = s_force_open ? "远程主机" : whitelist_name(s_pending_id);
        if (!name) name = s_pending_id;

        /* 防尾随：同一工号 30 秒内重复开门判异常（远程指令不检查） */
        if (!s_force_open && s_prev_id[0] &&
            strcmp(s_prev_id, s_pending_id) == 0 &&
            time(NULL) - s_prev_open_ts < TAILGATE_WINDOW) {
            printf("[FSM] %s 短时间重复开门 -> 尾随异常\n", s_pending_id);
            door_record_add(name, s_pending_way, RES_TAILGATE);
            door_log_write("防尾随告警：工号=%s 距上次开门不足 %d 秒",
                           s_pending_id, TAILGATE_WINDOW);
            break;
        }

        was_force = s_force_open;
        if (!was_force)
            snprintf(s_last_id, sizeof(s_last_id), "%s", s_pending_id);
        snprintf(s_last_name, sizeof(s_last_name), "%s", name);
        s_force_open = 0;
        door_open();
        door_sim_set_open(1);
        s_timer = 0;
        s_state = ST_UNLOCKED;
        printf("[FSM] %s(%s) 开门成功 -> UNLOCKED，D7 亮\n", name, s_pending_id);
        door_record_add(name, s_pending_way, RES_SUCCESS);
        door_log_write("开门成功：工号=%s 人员=%s 方式=%s",
                       s_pending_id, name, s_pending_way);
        if (!was_force) {
            snprintf(s_prev_id, sizeof(s_prev_id), "%s", s_pending_id);
            s_prev_open_ts = time(NULL);
        }
        break;
    }

    case ST_UNLOCKED:
        s_timer++;
        if (!door_is_open()) {
            door_close();
            s_timer = 0;
            s_state = ST_LOCKED;
            printf("[FSM] 门已关 -> 自动关锁 LOCKED，D7 灭\n");
            door_log_write("门已关闭，自动关锁");
        } else if (s_timer >= ALARM_TICKS) {
            s_state = ST_ALARM;
            s_timer = 0;
            s_blink = 0;
            s_alarm_evt = 1;          /* 通知 UI 弹告警窗 */
            printf("[FSM] 门超时未关 -> 告警 ALARM，D7 闪烁\n");
            door_record_add(s_last_name[0] ? s_last_name : "-", "系统",
                            RES_TIMEOUT);
            door_log_write("门长时间未关，触发告警");
        }
        break;

    case ST_ALARM:
        s_blink++;
        if (s_blink % 5 == 0)
            hal_led_set(1, (s_blink / 5) % 2);
        if (!door_is_open()) {
            door_close();
            s_state = ST_LOCKED;
            s_timer = 0;
            printf("[FSM] 门已关 -> 解除告警并关锁 LOCKED\n");
            door_log_write("门已关闭，解除告警并关锁");
        }
        break;
    }
}

int door_fsm_get_state(void)
{
    return (int)s_state;
}

int door_fsm_take_alarm(void)
{
    int v = s_alarm_evt;
    s_alarm_evt = 0;
    return v;
}
