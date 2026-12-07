#ifndef __DOOR_LOCK_H
#define __DOOR_LOCK_H

/* 门锁初始化（内部会打开串口连接 STM32 从机） */
int  door_lock_init(void);

/* 开锁 / 关锁：下发串口指令，从机驱动舵机；同时点 D7 指示 */
int  door_open(void);
int  door_close(void);

/* 读门磁：1=门开着，0=门已关上（状态机用的是软件模拟值） */
int  door_is_open(void);

/* 演示用：设置模拟门磁 */
void door_sim_set_open(int open);

/* 轮询串口，处理从机主动上报的门磁状态帧（建议每 100ms 调用一次） */
void door_lock_poll(void);

/* 从机是否在线：收到过任意合法帧返回 1 */
int  door_slave_online(void);

/* 从机上报的真实门磁状态：1=开 0=关 */
int  door_hw_state(void);

#endif
