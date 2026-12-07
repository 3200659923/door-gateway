#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "net_server.h"
#include "door_fsm.h"
#include "door_log.h"
#include "door_record.h"
#include "whitelist.h"

#define SERVER_PORT           8888
#define BUF_LEN               512
#define MAX_CLIENTS           8
#define HEARTBEAT_TIMEOUT_SEC 30

typedef struct {
    int fd;
    int used;
} client_slot_t;

static client_slot_t s_clients[MAX_CLIENTS];
static int s_client_count = 0;
static pthread_mutex_t s_lock = PTHREAD_MUTEX_INITIALIZER;

static void parse_str_field(const char *json, const char *key, char *out, int len)
{
    char pat[32];
    const char *p;
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    p = strstr(json, pat);
    if (!p) { out[0] = '\0'; return; }
    p = strchr(p, ':');
    if (!p) { out[0] = '\0'; return; }
    p = strchr(p, '"');
    if (!p) { out[0] = '\0'; return; }
    p++;
    while (*p && *p != '"' && len-- > 1)
        *out++ = *p++;
    *out = '\0';
}

/* ---------------- Token 防重放（时间戳 + 随机数 + 签名） ----------------
 * 客户端每条开门指令带 ts / nonce / sign：
 *   sign = FNV1a32(ts + nonce + 共享密钥)，输出 8 位 hex
 * 服务器校验：时间窗口 ±60 秒、签名一致、nonce 未在窗口内出现过
 */
#define TOKEN_WINDOW_SEC 60
#define NONCE_POOL_SIZE  128
#define TOKEN_SECRET     "DOOR_SECRET_2026"

typedef struct {
    char nonce[32];
    long ts;
    int  used;
} nonce_slot_t;

static nonce_slot_t s_nonce_pool[NONCE_POOL_SIZE];
static pthread_mutex_t s_token_lock = PTHREAD_MUTEX_INITIALIZER;

static uint32_t fnv1a32(const char *s)
{
    uint32_t h = 2166136261u;
    while (*s) {
        h ^= (uint8_t)*s++;
        h *= 16777619u;
    }
    return h;
}

static uint32_t token_sign(long ts, const char *nonce)
{
    char msg[128];
    snprintf(msg, sizeof(msg), "%ld%s%s", ts, nonce, TOKEN_SECRET);
    return fnv1a32(msg);
}

/* 返回 0 通过；-1 字段缺失或时间戳过期；-2 签名错或 nonce 重放 */
static int token_verify(const char *ts_str, const char *nonce, const char *sign)
{
    long ts, now;
    int i, free_slot = -1;

    if (!ts_str[0] || !nonce[0] || !sign[0]) return -1;

    ts = atol(ts_str);
    now = (long)time(NULL);
    if (now - ts > TOKEN_WINDOW_SEC || ts - now > TOKEN_WINDOW_SEC)
        return -1;

    if ((uint32_t)strtoul(sign, NULL, 16) != token_sign(ts, nonce))
        return -2;

    pthread_mutex_lock(&s_token_lock);
    for (i = 0; i < NONCE_POOL_SIZE; i++) {
        nonce_slot_t *s = &s_nonce_pool[i];
        if (s->used && now - s->ts > TOKEN_WINDOW_SEC)
            s->used = 0;                                   /* 过期清理 */
        if (s->used && strcmp(s->nonce, nonce) == 0) {
            pthread_mutex_unlock(&s_token_lock);
            return -2;                                     /* nonce 重放 */
        }
        if (!s->used && free_slot < 0) free_slot = i;
    }
    if (free_slot < 0) free_slot = 0;
    snprintf(s_nonce_pool[free_slot].nonce,
             sizeof(s_nonce_pool[free_slot].nonce), "%s", nonce);
    s_nonce_pool[free_slot].ts = ts;
    s_nonce_pool[free_slot].used = 1;
    pthread_mutex_unlock(&s_token_lock);
    return 0;
}

/* 每个客户端一个线程：长连接 + 心跳超时 + 断连清理 */
static void *client_thread(void *arg)
{
    int idx = (int)(intptr_t)arg;
    int fd = s_clients[idx].fd;
    struct timeval tv;
    char buf[BUF_LEN];
    ssize_t n;

    tv.tv_sec = HEARTBEAT_TIMEOUT_SEC;
    tv.tv_usec = 0;
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    printf("[NET] 客户端线程启动 slot=%d fd=%d\n", idx, fd);

    while (1) {
        char id[64], cmd[32], pwd[64];
        char ts[32], nonce[32], sign[32];

        memset(buf, 0, sizeof(buf));
        n = recv(fd, buf, sizeof(buf) - 1, 0);
        if (n <= 0) {
            if (n == 0)
                printf("[NET] 客户端主动断开 slot=%d\n", idx);
            else
                printf("[NET] 心跳超时，断开 slot=%d\n", idx);
            break;
        }
        buf[n] = '\0';

        parse_str_field(buf, "id", id, sizeof(id));
        parse_str_field(buf, "cmd", cmd, sizeof(cmd));
        parse_str_field(buf, "pwd", pwd, sizeof(pwd));
        parse_str_field(buf, "ts", ts, sizeof(ts));
        parse_str_field(buf, "nonce", nonce, sizeof(nonce));
        parse_str_field(buf, "sign", sign, sizeof(sign));
        printf("[NET] 收到：%s -> id=%s cmd=%s pwd=%s\n", buf, id, cmd,
               pwd[0] ? "***" : "-");

        if (strcmp(cmd, "heartbeat") == 0) {
        printf("[NET] 心跳 slot=%d\n", idx);
        } else if (strcmp(cmd, "pull") == 0) {
            const door_record_t *p;
            char tbuf[32], line[200];
            struct tm tmv;

            printf("[NET] 客户端拉取历史记录 slot=%d\n", idx);
            for (p = door_record_head(); p; p = p->next) {
                localtime_r(&p->ts, &tmv);
                strftime(tbuf, sizeof(tbuf), "%Y-%m-%d %H:%M:%S", &tmv);
                snprintf(line, sizeof(line),
                         "{\"time\":\"%s\",\"user\":\"%s\",\"way\":\"%s\",\"result\":%d}\n",
                         tbuf, p->user, p->way, p->result);
                send(fd, line, strlen(line), 0);
            }
            send(fd, "{\"ack\":0,\"end\":1}\n", 18, 0);
            continue;
        } else if (strcmp(cmd, "close") == 0) {
            door_fsm_request_close();
        } else if (id[0]) {
            /* 先校验 Token（时间戳+nonce+签名），防指令重放 */
            int tv = token_verify(ts, nonce, sign);
            if (tv < 0) {
                printf("[NET] Token 校验失败：工号=%s code=%d\n", id, tv);
                door_log_write("Token 校验失败：工号=%s code=%d", id, tv);
                send(fd, tv == -1 ? "{\"ack\":-5}\n" : "{\"ack\":-6}\n",
                     11, 0);
                continue;
            }
            /* 开门必须带工号 + 密码，和屏幕端同一套白名单 */
            if (pwd[0] == '\0') {
                printf("[NET] 拒绝：缺少 pwd 字段\n");
                send(fd, "{\"ack\":-4}\n", 11, 0);   /* 需要密码 */
                continue;
            }
            if (!whitelist_check(id)) {
                door_record_add(id, "网络", RES_DENIED);
                door_log_write("网络开门拒绝：工号=%s 未登记", id);
                send(fd, "{\"ack\":-2}\n", 11, 0);   /* 工号未登记 */
                continue;
            }
            if (!whitelist_verify(id, pwd)) {
                door_record_add(id, "网络", RES_DENIED);
                door_log_write("网络开门拒绝：工号=%s 密码错误", id);
                send(fd, "{\"ack\":-3}\n", 11, 0);   /* 密码错误 */
                continue;
            }
            door_fsm_request_open_ex(id, "网络");
            send(fd, "{\"ack\":0}\n", 10, 0);
            continue;
        }
        send(fd, "{\"ack\":0}\n", 10, 0);
    }

    close(fd);
    pthread_mutex_lock(&s_lock);
    s_clients[idx].fd = -1;
    s_clients[idx].used = 0;
    s_client_count--;
    pthread_mutex_unlock(&s_lock);
    printf("[NET] 线程退出 slot=%d，当前连接数=%d\n", idx, s_client_count);
    return NULL;
}

/* 主线程：accept 并为每个客户端分配槽位、创建线程 */
static void *server_thread(void *arg)
{
    int lfd, cfd, opt, i;
    struct sockaddr_in addr, caddr;
    socklen_t clen;
    pthread_t tid;

    for (i = 0; i < MAX_CLIENTS; i++) {
        s_clients[i].fd = -1;
        s_clients[i].used = 0;
    }

    lfd = socket(AF_INET, SOCK_STREAM, 0);
    if (lfd < 0) { perror("socket"); return NULL; }
    opt = 1;
    setsockopt(lfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(SERVER_PORT);
    if (bind(lfd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        perror("bind"); close(lfd); return NULL;
    }
    if (listen(lfd, MAX_CLIENTS) < 0) {
        perror("listen"); close(lfd); return NULL;
    }
    printf("[NET] TCP Server 监听端口 %d，最多 %d 客户端\n", SERVER_PORT, MAX_CLIENTS);
    door_log_write("TCP Server 启动（多客户端），端口=8888");

    while (1) {
        int slot = -1;

        clen = sizeof(caddr);
        cfd = accept(lfd, (struct sockaddr *)&caddr, &clen);
        if (cfd < 0) { perror("accept"); continue; }

        pthread_mutex_lock(&s_lock);
        for (i = 0; i < MAX_CLIENTS; i++) {
            if (!s_clients[i].used) { slot = i; break; }
        }
        if (slot < 0) {
            pthread_mutex_unlock(&s_lock);
            printf("[NET] 连接已满，拒绝新客户端\n");
            send(cfd, "{\"ack\":-1}\n", 10, 0);
            close(cfd);
            continue;
        }
        s_clients[slot].fd = cfd;
        s_clients[slot].used = 1;
        s_client_count++;
        pthread_mutex_unlock(&s_lock);

        printf("[NET] 客户端接入：%s slot=%d\n",
               inet_ntoa(caddr.sin_addr), slot);

        if (pthread_create(&tid, NULL, client_thread,
                           (void *)(intptr_t)slot) != 0) {
            perror("pthread_create client");
            close(cfd);
            pthread_mutex_lock(&s_lock);
            s_clients[slot].fd = -1;
            s_clients[slot].used = 0;
            s_client_count--;
            pthread_mutex_unlock(&s_lock);
            continue;
        }
        pthread_detach(tid);
    }
    close(lfd);
    return NULL;
}

int net_server_start(void)
{
    pthread_t tid;
    if (pthread_create(&tid, NULL, server_thread, NULL) != 0) {
        perror("pthread_create");
        return -1;
    }
    pthread_detach(tid);
    return 0;
}

int net_server_is_connected(void)
{
    int v;
    pthread_mutex_lock(&s_lock);
    v = s_client_count > 0 ? 1 : 0;
    pthread_mutex_unlock(&s_lock);
    return v;
}
