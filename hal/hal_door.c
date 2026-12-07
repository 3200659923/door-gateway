#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <termios.h>
#include <sys/select.h>
#include <sys/time.h>

#include "hal_led.h"
#include "door_lock.h"

/* ---------------- 与 STM32 从机的串口协议 ----------------
 * 帧格式：AA 55 CMD DATA CRC_L CRC_H   共 6 字节
 * CRC16-Modbus（0xA001，初值 0xFFFF），只算 CMD + DATA 两字节
 * 命令：  0x01 开门   0x02 关门   0x03 门磁上报   0x04 ACK
 */
#define SLAVE_DEV     "/dev/ttySAC1"

#define FRAME_HEAD0   0xAA
#define FRAME_HEAD1   0x55
#define FRAME_LEN     6

#define CMD_OPEN      0x01
#define CMD_CLOSE     0x02
#define CMD_STATUS    0x03
#define CMD_ACK       0x04

#define ACK_TIMEOUT_MS  300
#define ACK_RETRY       3

static int s_fd = -1;           /* 串口句柄，-1 表示未打开 */
static int s_door_open = 0;     /* 软件门磁（开门瞬间先置位，也作离线兜底） */
static int s_hw_open = 0;       /* 从机上报的真实门磁状态 */
static int s_slave_online = 0;  /* 链路是否建立（收到过合法帧） */

/* CRC16-Modbus */
static uint16_t crc16(const uint8_t *p, int len)
{
    uint16_t crc = 0xFFFF;
    int i, j;

    for (i = 0; i < len; i++) {
        crc ^= p[i];
        for (j = 0; j < 8; j++) {
            if (crc & 1) crc = (uint16_t)((crc >> 1) ^ 0xA001);
            else         crc = (uint16_t)(crc >> 1);
        }
    }
    return crc;
}

static long long now_ms(void)
{
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (long long)tv.tv_sec * 1000LL + (long long)(tv.tv_usec / 1000);
}

/* 打开串口：115200 8N1 原始模式，非阻塞 */
static int open_serial(void)
{
    struct termios tio;
    int fd;

    fd = open(SLAVE_DEV, O_RDWR | O_NOCTTY | O_NONBLOCK);
    if (fd < 0) {
        printf("[DOOR] 打不开 %s（%s），降级为 LED 模拟\n",
               SLAVE_DEV, strerror(errno));
        return -1;
    }

    memset(&tio, 0, sizeof(tio));
    cfmakeraw(&tio);
    tio.c_cflag |= (CLOCAL | CREAD);
    tio.c_cflag &= ~CRTSCTS;
    tio.c_cflag &= ~CSTOPB;
    tio.c_cflag &= ~PARENB;
    tio.c_cflag &= ~CSIZE;
    tio.c_cflag |= CS8;
    tio.c_cc[VMIN]  = 0;
    tio.c_cc[VTIME] = 0;
    cfsetispeed(&tio, B115200);
    cfsetospeed(&tio, B115200);

    tcflush(fd, TCIOFLUSH);
    if (tcsetattr(fd, TCSANOW, &tio) < 0) {
        printf("[DOOR] 串口参数设置失败：%s\n", strerror(errno));
        close(fd);
        return -1;
    }

    printf("[DOOR] 串口 %s 已打开，115200 8N1\n", SLAVE_DEV);
    return fd;
}

static void send_frame(uint8_t cmd, uint8_t data)
{
    uint8_t  f[FRAME_LEN];
    uint16_t c;

    if (s_fd < 0) return;

    f[0] = FRAME_HEAD0;
    f[1] = FRAME_HEAD1;
    f[2] = cmd;
    f[3] = data;
    c = crc16(&f[2], 2);
    f[4] = (uint8_t)(c & 0xFF);
    f[5] = (uint8_t)((c >> 8) & 0xFF);

    if (write(s_fd, f, FRAME_LEN) != FRAME_LEN)
        printf("[DOOR] 串口写入不完整\n");
    tcdrain(s_fd);
}

/* 等指定命令的 ACK，超时返回 -1 */
static int wait_ack(uint8_t want, int timeout_ms)
{
    uint8_t  buf[64];
    uint8_t  rx[FRAME_LEN];
    int      idx = 0, n, i;
    uint16_t c;
    long long end = now_ms() + timeout_ms;
    struct timeval tv;
    fd_set   rfds;

    if (s_fd < 0) return -1;

    while (1) {
        long long left = end - now_ms();
        if (left <= 0) break;

        tv.tv_sec  = (time_t)(left / 1000);
        tv.tv_usec = (suseconds_t)((left % 1000) * 1000);

        FD_ZERO(&rfds);
        FD_SET(s_fd, &rfds);
        if (select(s_fd + 1, &rfds, NULL, NULL, &tv) <= 0) continue;

        n = (int)read(s_fd, buf, sizeof(buf));
        if (n <= 0) continue;

        for (i = 0; i < n; i++) {
            uint8_t b = buf[i];

            if (idx == 0) {
                if (b == FRAME_HEAD0) rx[idx++] = b;
            } else if (idx == 1) {
                if (b == FRAME_HEAD1) rx[idx++] = b;
                else                  idx = 0;
            } else {
                rx[idx++] = b;
                if (idx >= FRAME_LEN) {
                    idx = 0;
                    c = crc16(&rx[2], 2);
                    if ((c & 0xFF) == rx[4] && ((c >> 8) & 0xFF) == rx[5]) {
                        s_slave_online = 1;
                        if (rx[2] == CMD_ACK && rx[3] == want) return 0;
                        if (rx[2] == CMD_STATUS) {
                            s_hw_open = rx[3] ? 1 : 0;
                            printf("[DOOR] 从机门磁：%s\n",
                                   s_hw_open ? "开" : "关");
                        }
                    }
                }
            }
        }
    }
    return -1;
}

static int send_cmd_wait_ack(uint8_t cmd)
{
    int retry;

    if (s_fd < 0) return -1;

    for (retry = 0; retry < ACK_RETRY; retry++) {
        send_frame(cmd, 0);
        if (wait_ack(cmd, ACK_TIMEOUT_MS) == 0)
            return 0;
    }
    return -1;
}

/* 非阻塞读取串口，解析从机主动上报的状态帧 */
void door_lock_poll(void)
{
    uint8_t  buf[64];
    uint8_t  rx[FRAME_LEN];
    static int idx = 0;
    int      n, i;
    uint16_t c;

    if (s_fd < 0) return;

    while ((n = (int)read(s_fd, buf, sizeof(buf))) > 0) {
        for (i = 0; i < n; i++) {
            uint8_t b = buf[i];

            if (idx == 0) {
                if (b == FRAME_HEAD0) rx[idx++] = b;
            } else if (idx == 1) {
                if (b == FRAME_HEAD1) rx[idx++] = b;
                else                  idx = 0;
            } else {
                rx[idx++] = b;
                if (idx >= FRAME_LEN) {
                    idx = 0;
                    c = crc16(&rx[2], 2);
                    if ((c & 0xFF) == rx[4] && ((c >> 8) & 0xFF) == rx[5]) {
                        s_slave_online = 1;
                        if (rx[2] == CMD_STATUS) {
                            s_hw_open = rx[3] ? 1 : 0;
                            printf("[DOOR] 从机门磁：%s\n",
                                   s_hw_open ? "开" : "关");
                        }
                    }
                }
            }
        }
    }
}

int door_lock_init(void)
{
    hal_led_init();
    s_door_open = 0;
    s_hw_open = 0;
    s_slave_online = 0;

    s_fd = open_serial();

    if (s_fd >= 0) {
        /* 先下发一次关门，确认从机在线并让舵机回到锁门位 */
        if (send_cmd_wait_ack(CMD_CLOSE) == 0) {
            printf("[DOOR] 从机在线，舵机已锁门\n");
        } else {
            printf("[DOOR] 从机无应答，先按 LED 模拟运行\n");
        }
    }
    return 0;
}

int door_open(void)
{
    hal_led_set(1, 1);            /* D7 亮 = 开锁 */
    if (s_fd < 0) return 0;

    if (send_cmd_wait_ack(CMD_OPEN) == 0) {
        printf("[DOOR] 开门指令已下发，从机 ACK 正常\n");
        return 0;
    }
    printf("[DOOR] 开门指令无应答（从机掉线？）\n");
    return -1;
}

int door_close(void)
{
    hal_led_set(1, 0);            /* D7 灭 = 关锁 */
    if (s_fd < 0) return 0;

    if (send_cmd_wait_ack(CMD_CLOSE) == 0) {
        printf("[DOOR] 关门指令已下发，从机 ACK 正常\n");
        return 0;
    }
    printf("[DOOR] 关门指令无应答（从机掉线？）\n");
    return -1;
}

int door_is_open(void)
{
    /* 混合门磁：
       从机在线时以真实门磁 s_hw_open 为准；
       软件刚置开、硬件还没上报（s_door_open=1, s_hw_open=0）时保持开，
       避免开门瞬间被误判为已关；
       从机离线时回退软件模拟 s_door_open。 */
    if (s_slave_online) {
        if (s_door_open && !s_hw_open) return 1;
        return s_hw_open;
    }
    return s_door_open;
}

void door_sim_set_open(int open)
{
    s_door_open = open;
}

/* 从机是否在线（收到过任何合法帧） */
int door_slave_online(void)
{
    return s_slave_online;
}

/* 从机上报的真实门磁状态 */
int door_hw_state(void)
{
    return s_hw_open;
}
