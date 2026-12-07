#ifndef __DOOR_FSM_H
#define __DOOR_FSM_H

void door_fsm_init(void);
void door_fsm_request_open(const char *id);              /* 方式记为"网络" */
void door_fsm_request_open_ex(const char *id, const char *way);
/* 远程开门：不走白名单校验，记录里的人员写 who */
void door_fsm_request_remote(const char *who);
void door_fsm_request_close(void);
void door_fsm_tick(void);
void door_fsm_on_touch(void);
/* 返回当前状态：0=关锁 1=开锁 2=告警 */
int door_fsm_get_state(void);
/* 取出并清除"门超时未关"事件，1=有新告警（只取一次） */
int door_fsm_take_alarm(void);

#endif
