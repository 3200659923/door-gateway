#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "lvgl.h"
#include "hal_lvgl_port.h"
#include "door_fsm.h"
#include "door_record.h"
#include "door_lock.h"
#include "door_log.h"
#include "whitelist.h"
#include "net_server.h"
#include "admin.h"

LV_FONT_DECLARE(zh_font);
LV_FONT_DECLARE(lv_font_montserrat_14);

/* ---------- 科技感主题配色（深色 + 霓虹） ---------- */
#define C_BG     0x0A0F1E   /* 屏幕背景：近黑深蓝 */
#define C_BAR    0x0D1526   /* 顶栏：深色 */
#define C_CARD   0x121E36   /* 卡片面板 */
#define C_CARD2  0x162644   /* 列表项 / 按钮底 */
#define C_LINE   0x1E3A5F   /* 边框 / 分隔线 */
#define C_CYAN   0x00E5FF   /* 主强调：霓虹青 */
#define C_BLUE   0x2979FF   /* 次强调：亮蓝 */
#define C_GREEN  0x00E676   /* 成功：霓虹绿 */
#define C_ORANGE 0xFF9100   /* 警告橙 */
#define C_RED    0xFF5252   /* 错误：霓虹红 */
#define C_TEXT   0xEAF6FF   /* 主文字：冷白 */
#define C_SUB    0x7C8DB5   /* 次文字：灰蓝 */

static lv_obj_t *scr_main, *scr_record, *scr_white, *scr_add, *scr_pwd, *scr_open;
static lv_obj_t *scr_editpwd, *scr_chgpwd;
static lv_obj_t *s_pwd_ta, *s_pwd_kb;
static lv_obj_t *s_edit_id_label, *s_edit_pwd_ta, *s_edit_kb;  /* 改工号开门密码 */
static lv_obj_t *s_old_ta, *s_new_ta, *s_chg_kb;               /* 改管理密码 */
static lv_obj_t *s_open_ta, *s_open_pwd_ta, *s_open_kb;   /* 开门验证：工号+密码 */
static lv_obj_t *s_time_label, *s_state_label, *s_net_label, *s_slave_label;
static lv_obj_t *rec_list, *white_list;
static lv_obj_t *s_id_ta, *s_name_ta, *s_addpwd_ta;
static lv_obj_t *s_ime, *s_kb;   /* 拼音控制器、键盘 */
static lv_obj_t *s_main_btn, *s_main_btn_lbl;
static lv_obj_t *s_user_label;                  /* 主界面当前用户 */
static char s_cur_id[WL_ID_LEN];                /* 已登录工号，空=未登录 */
static char s_cur_name[WL_NAME_LEN];
static char s_del_id[WL_ID_LEN];
static char s_edit_id[WL_ID_LEN];       /* 正在改密码的工号 */
static char s_wl_ids[WL_MAX][WL_ID_LEN];
static int s_admin_action;      /* 0=进白名单 1=清空记录 2=远程开门 */

/* ---------- 基础工具 ---------- */

/* 霓虹发光阴影 */
static void tech_glow(lv_obj_t *o, lv_color_t c, int w)
{
    lv_obj_set_style_shadow_color(o, c, 0);
    lv_obj_set_style_shadow_width(o, w, 0);
    lv_obj_set_style_shadow_spread(o, 0, 0);
    lv_obj_set_style_shadow_opa(o, LV_OPA_60, 0);
}

/* 描边风格按钮：深色卡片底 + 指定色细边框 + 圆角 */
static void tech_outline_btn(lv_obj_t *o, uint32_t accent)
{
    lv_obj_set_style_bg_color(o, lv_color_hex(C_CARD2), 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(o, lv_color_hex(accent), 0);
    lv_obj_set_style_border_width(o, 1, 0);
    lv_obj_set_style_radius(o, 12, 0);
}

/* 科技感输入框：深色底 + 青色细边框 + 青色光标 */
static void tech_textarea(lv_obj_t *ta)
{
    lv_obj_set_style_bg_color(ta, lv_color_hex(C_CARD), 0);
    lv_obj_set_style_bg_opa(ta, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(ta, lv_color_hex(C_CYAN), 0);
    lv_obj_set_style_border_width(ta, 1, 0);
    lv_obj_set_style_radius(ta, 10, 0);
    lv_obj_set_style_text_color(ta, lv_color_hex(C_TEXT), 0);
}

static lv_obj_t *make_screen(void)
{
    lv_obj_t *s = lv_obj_create(NULL);
    lv_obj_set_style_text_font(s, &zh_font, 0);
    lv_obj_set_style_bg_color(s, lv_color_hex(C_BG), 0);
    lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
    return s;
}

static lv_obj_t *make_topbar(lv_obj_t *parent, const char *title)
{
    lv_obj_t *bar, *back, *bl, *tt;

    bar = lv_obj_create(parent);
    lv_obj_set_size(bar, 800, 60);
    lv_obj_align(bar, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(bar, lv_color_hex(C_BAR), 0);
    lv_obj_set_style_radius(bar, 0, 0);
    /* 顶栏底部一条霓虹青分隔线 */
    lv_obj_set_style_border_color(bar, lv_color_hex(C_CYAN), 0);
    lv_obj_set_style_border_width(bar, 2, 0);
    lv_obj_set_style_border_side(bar, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE);

    back = lv_btn_create(bar);
    lv_obj_set_size(back, 100, 44);
    lv_obj_align(back, LV_ALIGN_LEFT_MID, 10, 0);
    tech_outline_btn(back, C_CYAN);
    bl = lv_label_create(back);
    lv_label_set_text(bl, "返回");
    lv_obj_set_style_text_color(bl, lv_color_hex(C_CYAN), 0);
    lv_obj_center(bl);

    tt = lv_label_create(bar);
    lv_label_set_text(tt, title);
    lv_obj_set_style_text_color(tt, lv_color_hex(C_TEXT), 0);
    lv_obj_align(tt, LV_ALIGN_CENTER, 0, 0);

    return back;
}

static void style_list(lv_obj_t *list)
{
    lv_obj_set_style_bg_color(list, lv_color_hex(C_BG), 0);
    lv_obj_set_style_border_width(list, 0, 0);
    lv_obj_set_style_pad_all(list, 12, 0);
    lv_obj_set_style_pad_row(list, 12, 0);
    lv_obj_set_flex_flow(list, LV_FLEX_FLOW_COLUMN);
}

static lv_obj_t *add_item_label(lv_obj_t *list, const char *txt)
{
    lv_obj_t *lb = lv_label_create(list);
    lv_label_set_text(lb, txt);
    lv_obj_set_style_text_color(lb, lv_color_hex(C_TEXT), 0);
    lv_obj_set_width(lb, lv_pct(100));
    lv_obj_set_style_pad_ver(lb, 10, 0);
    lv_obj_set_style_pad_hor(lb, 14, 0);
    lv_obj_set_style_bg_color(lb, lv_color_hex(C_CARD), 0);
    lv_obj_set_style_bg_opa(lb, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(lb, lv_color_hex(C_LINE), 0);
    lv_obj_set_style_border_width(lb, 1, 0);
    lv_obj_set_style_radius(lb, 10, 0);
    return lb;
}

/* ---------- 列表刷新 ---------- */
static void refresh_record(void)
{
    const door_record_t *p;

    lv_obj_clean(rec_list);
    if (!door_record_head()) {
        lv_obj_t *empty = lv_label_create(rec_list);
        lv_label_set_text(empty, "暂无记录");
        lv_obj_set_style_text_color(empty, lv_color_hex(C_SUB), 0);
        return;
    }

    for (p = door_record_head(); p; p = p->next) {
        char tbuf[32], line[128];
        const char *res;
        struct tm tmv;

        localtime_r(&p->ts, &tmv);
        strftime(tbuf, sizeof(tbuf), "%m-%d %H:%M:%S", &tmv);
        res = p->result == RES_SUCCESS ? "成功"
            : p->result == RES_DENIED  ? "拒绝"
            : p->result == RES_TIMEOUT ? "超时" : "尾随";
        snprintf(line, sizeof(line), "%s  %s  %s  %s",
                 tbuf, p->user, p->way, res);
        add_item_label(rec_list, line);
    }
}

static void mbox_del_event_cb(lv_event_t *e);
static void white_item_click_cb(lv_event_t *e);

static void refresh_white(void)
{
    int i, n = whitelist_count();

    lv_obj_clean(white_list);
    if (n == 0) {
        lv_obj_t *empty = lv_label_create(white_list);
        lv_label_set_text(empty, "暂无白名单");
        lv_obj_set_style_text_color(empty, lv_color_hex(C_SUB), 0);
        return;
    }

    for (i = 0; i < n; i++) {
        const wl_item_t *it = whitelist_get(i);
        lv_obj_t *btn, *lbl;
        char line[96];

        snprintf(s_wl_ids[i], WL_ID_LEN, "%s", it->id);
        snprintf(line, sizeof(line), "%s  %s", it->id, it->name);

        btn = lv_btn_create(white_list);
        lv_obj_set_width(btn, lv_pct(100));
        lv_obj_set_style_bg_color(btn, lv_color_hex(C_CARD), 0);
        lv_obj_set_style_border_color(btn, lv_color_hex(C_LINE), 0);
        lv_obj_set_style_border_width(btn, 1, 0);
        lv_obj_set_style_radius(btn, 10, 0);
        lv_obj_add_event_cb(btn, white_item_click_cb,
                            LV_EVENT_CLICKED, (void *)(intptr_t)i);

        lbl = lv_label_create(btn);
        lv_label_set_text(lbl, line);
        lv_obj_set_style_text_color(lbl, lv_color_hex(C_TEXT), 0);
        lv_obj_center(lbl);
    }
}

static void white_item_click_cb(lv_event_t *e)
{
    static const char *btns[] = {"改密码", "删除", "取消", ""};
    lv_obj_t *mbox, *btnm;
    int idx = (int)(intptr_t)lv_event_get_user_data(e);

    snprintf(s_del_id, sizeof(s_del_id), "%s", s_wl_ids[idx]);

    mbox = lv_msgbox_create(lv_scr_act(), "人员操作",
                            "请选择要对本人员执行的操作", btns, false);

    /* 关键：给弹窗整体和按钮矩阵设置中文字体，按钮大小才正常 */
    lv_obj_set_style_text_font(mbox, &zh_font, 0);
    btnm = lv_msgbox_get_btns(mbox);
    lv_obj_set_style_text_font(btnm, &zh_font, 0);

    /* 固定宽度，避免自适应异常 */
    lv_obj_set_width(mbox, 320);

    lv_obj_add_event_cb(mbox, mbox_del_event_cb,
                        LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_center(mbox);
}


static void mbox_del_event_cb(lv_event_t *e)
{
    lv_obj_t *mbox = lv_event_get_current_target(e);
    const char *txt = lv_msgbox_get_active_btn_text(mbox);
    char line[96];

    if (!txt) {
        lv_msgbox_close(mbox);
        return;
    }

    if (strcmp(txt, "改密码") == 0) {
        snprintf(s_edit_id, sizeof(s_edit_id), "%s", s_del_id);
        lv_msgbox_close(mbox);
        snprintf(line, sizeof(line), "工号 %s 的新开门密码", s_edit_id);
        lv_label_set_text(s_edit_id_label, line);
        lv_textarea_set_text(s_edit_pwd_ta, "");
        if (s_edit_kb) lv_obj_add_flag(s_edit_kb, LV_OBJ_FLAG_HIDDEN);
        lv_scr_load_anim(scr_editpwd, LV_SCR_LOAD_ANIM_MOVE_LEFT, 300, 0, false);
        return;
    }

    if (strcmp(txt, "删除") == 0) {
        whitelist_delete(s_del_id);
        door_log_write("白名单删除：工号=%s 操作人=管理员", s_del_id);
        refresh_white();
    }
    lv_msgbox_close(mbox);
}



/* ---------- 从上位机取时间 ----------
 * 板子没有 RTC 电池，开机时间会退回到 1970。
 * 上位机上跑着 timesrv.py（监听 8889），连上就回一行 epoch 秒。
 * 拿到就 settimeofday，拿不到再走下面的编译时间兜底。
 */
#define TIME_HOST "192.168.3.200"
#define TIME_PORT 8889

static int sync_time_from_host(void)
{
    int fd, n, i;
    struct sockaddr_in sa;
    struct timeval tv;
    char buf[32];
    long ts;

    for (i = 0; i < 3; i++) {
        fd = socket(AF_INET, SOCK_STREAM, 0);
        if (fd < 0) return -1;

        tv.tv_sec  = 1;
        tv.tv_usec = 0;
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

        memset(&sa, 0, sizeof(sa));
        sa.sin_family      = AF_INET;
        sa.sin_port        = htons(TIME_PORT);
        sa.sin_addr.s_addr = inet_addr(TIME_HOST);

        if (connect(fd, (struct sockaddr *)&sa, sizeof(sa)) == 0) {
            n = recv(fd, buf, sizeof(buf) - 1, 0);
            close(fd);
            if (n > 0) {
                buf[n] = '\0';
                ts = atol(buf);
                if (ts > 1735689600L) {
                    tv.tv_sec  = ts;
                    tv.tv_usec = 0;
                    if (settimeofday(&tv, NULL) == 0) return 0;
                }
            }
        } else {
            close(fd);
        }
        sleep(1);
    }
    return -1;
}

/* ---------- 时间兜底 ----------
 * 板子 RTC 没电池时开机会退回到 1970，导致记录时间全错。
 * 若系统时间早于 2025 年，就按编译时间校准一次（需 root）。
 */
static void fix_clock(void)
{
    static const char *mon[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    struct tm tm_b;
    struct timeval tv;
    time_t now_t, build_t;
    char m[4];
    int d, y, hh, mm, ss, i;

    if (sync_time_from_host() == 0) {
        printf("[TIME] 已从上位机 %s 同步时间\n", TIME_HOST);
        return;
    }

    now_t = time(NULL);
    if (now_t > 1735689600L) return;      /* 2025-01-01 之后，认为正常 */

    if (sscanf(__DATE__, "%3s %d %d", m, &d, &y) != 3) return;
    if (sscanf(__TIME__, "%d:%d:%d", &hh, &mm, &ss) != 3) return;
    for (i = 0; i < 12; i++)
        if (strcmp(m, mon[i]) == 0) break;
    if (i >= 12) return;

    memset(&tm_b, 0, sizeof(tm_b));
    tm_b.tm_year = y - 1900;
    tm_b.tm_mon  = i;
    tm_b.tm_mday = d;
    tm_b.tm_hour = hh;
    tm_b.tm_min  = mm;
    tm_b.tm_sec  = ss;
    tm_b.tm_isdst = -1;
    build_t = mktime(&tm_b);
    if (build_t <= 0) return;

    tv.tv_sec = build_t;
    tv.tv_usec = 0;
    if (settimeofday(&tv, NULL) == 0)
        printf("[TIME] 板子时间异常，已按编译时间校准到 %s %s\n",
               __DATE__, __TIME__);
    else
        printf("[TIME] 板子时间异常，校准失败（需 root 权限）\n");
}

static void show_tip(const char *title, const char *text);

/* 刷新主界面的"当前用户"提示 */
static void refresh_user(void)
{
    char buf[96];

    if (!s_user_label) return;

    if (s_cur_id[0]) {
        snprintf(buf, sizeof(buf), "当前用户 %s %s", s_cur_name, s_cur_id);
        lv_obj_set_style_text_color(s_user_label, lv_color_hex(C_GREEN), 0);
    } else {
        snprintf(buf, sizeof(buf), "未登录 点开门先验证身份");
        lv_obj_set_style_text_color(s_user_label, lv_color_hex(C_SUB), 0);
    }
    lv_label_set_text(s_user_label, buf);
}

/* 退出登录：清掉当前身份，下次开门重新验证 */
static void logout_cb(lv_event_t *e)
{
    (void)e;

    s_cur_id[0] = '\0';
    s_cur_name[0] = '\0';
    refresh_user();
    show_tip("提示", "已退出登录");
}

/* ---------- 事件回调 ---------- */
static void main_btn_cb(lv_event_t *e)
{
    (void)e;
    if (door_fsm_get_state() == 0) {
        if (s_cur_id[0]) {
            /* 已登录：直接开门，不用再输 */
            door_fsm_request_open_ex(s_cur_id, "屏幕");
        } else {
            /* 未登录：先验证工号+密码 */
            lv_textarea_set_text(s_open_ta, "");
            lv_textarea_set_text(s_open_pwd_ta, "");
            if (s_open_kb) lv_obj_add_flag(s_open_kb, LV_OBJ_FLAG_HIDDEN);
            lv_scr_load_anim(scr_open, LV_SCR_LOAD_ANIM_MOVE_LEFT, 300, 0, false);
        }
    } else {
        door_fsm_request_close();        /* 开锁/告警 -> 关门 */
    }
}


static void to_record_cb(lv_event_t *e)
{
    (void)e;
    refresh_record();
    lv_scr_load_anim(scr_record, LV_SCR_LOAD_ANIM_MOVE_LEFT, 300, 0, false);
}

/* ---------- 清空开门记录（管理员密码通过后执行） ---------- */
/* 点"知道了"后关闭弹窗，再回到记录页；顺序不能反，否则弹窗会留在验证页上 */
static void clear_done_cb(lv_event_t *e)
{
    lv_obj_t *mb = lv_event_get_current_target(e);

    lv_msgbox_close(mb);
    lv_scr_load_anim(scr_record, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 0, false);
}

static void do_clear_record(void)
{
    static const char *btns[] = {"知道了", ""};
    lv_obj_t *mb;

    if (door_record_clear() == 0) {
        refresh_record();
        mb = lv_msgbox_create(lv_scr_act(), "提示", "记录已清空", btns, false);
    } else {
        mb = lv_msgbox_create(lv_scr_act(), "失败", "records.txt 写入失败",
                              btns, false);
    }
    lv_obj_set_style_text_font(mb, &zh_font, 0);
    lv_obj_set_style_text_font(lv_msgbox_get_btns(mb), &zh_font, 0);
    lv_obj_set_width(mb, 360);
    lv_obj_add_event_cb(mb, clear_done_cb, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_center(mb);
}

/* 清空记录：先过管理员密码，与白名单管理同一道关 */
static void to_clear_rec_cb(lv_event_t *e)
{
    (void)e;
    s_admin_action = 1;
    lv_textarea_set_text(s_pwd_ta, "");
    if (s_pwd_kb) lv_obj_add_flag(s_pwd_kb, LV_OBJ_FLAG_HIDDEN);
    lv_scr_load_anim(scr_pwd, LV_SCR_LOAD_ANIM_MOVE_LEFT, 300, 0, false);
}

static void to_white_cb(lv_event_t *e)
{
    (void)e;
    /* 进入白名单管理前先过管理员密码 */
    s_admin_action = 0;
    lv_textarea_set_text(s_pwd_ta, "");
    if (s_pwd_kb) lv_obj_add_flag(s_pwd_kb, LV_OBJ_FLAG_HIDDEN);
    lv_scr_load_anim(scr_pwd, LV_SCR_LOAD_ANIM_MOVE_LEFT, 300, 0, false);
}

/* 远程开门：同样先过管理员密码，通过后走 FSM 的远程通道 */
static void to_remote_cb(lv_event_t *e)
{
    (void)e;
    s_admin_action = 2;
    lv_textarea_set_text(s_pwd_ta, "");
    if (s_pwd_kb) lv_obj_add_flag(s_pwd_kb, LV_OBJ_FLAG_HIDDEN);
    lv_scr_load_anim(scr_pwd, LV_SCR_LOAD_ANIM_MOVE_LEFT, 300, 0, false);
}

static void to_add_cb(lv_event_t *e)
{
    (void)e;
    lv_textarea_set_text(s_id_ta, "");
    lv_textarea_set_text(s_name_ta, "");
    lv_scr_load_anim(scr_add, LV_SCR_LOAD_ANIM_MOVE_LEFT, 300, 0, false);
}

static void back_main_cb(lv_event_t *e)
{
    (void)e;
    lv_scr_load_anim(scr_main, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 0, false);
}

/* 管理员验证页返回：按来源回到记录页或主界面 */
static void back_pwd_cb(lv_event_t *e)
{
    (void)e;
    if (s_admin_action == 1)
        lv_scr_load_anim(scr_record, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 0, false);
    else
        lv_scr_load_anim(scr_main, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 0, false);
}

/* ---------- 管理员密码 ---------- */
static void pwd_msg_close_cb(lv_event_t *e)
{
    lv_obj_t *mb = lv_event_get_current_target(e);
    lv_msgbox_close(mb);
}

/* 输入框获得焦点：绑定键盘并弹出 */
static void pwd_ta_focus_cb(lv_event_t *e)
{
    lv_obj_t *ta = lv_event_get_target(e);
    lv_keyboard_set_textarea(s_pwd_kb, ta);
    lv_obj_clear_flag(s_pwd_kb, LV_OBJ_FLAG_HIDDEN);
}

/* 点击"确认"：校验密码 */
static void pwd_ok_cb(lv_event_t *e)
{
    (void)e;

    if (admin_verify(lv_textarea_get_text(s_pwd_ta))) {
        lv_textarea_set_text(s_pwd_ta, "");
        if (s_pwd_kb) lv_obj_add_flag(s_pwd_kb, LV_OBJ_FLAG_HIDDEN);

        if (s_admin_action == 1) {          /* 清空开门记录 */
            do_clear_record();          /* 弹提示，点"知道了"才回记录页 */
        } else if (s_admin_action == 2) {   /* 远程开门 */
            door_fsm_request_remote("远程主机");
            lv_scr_load_anim(scr_main, LV_SCR_LOAD_ANIM_MOVE_RIGHT,
                             300, 0, false);
        } else {                            /* 进白名单管理 */
            refresh_white();
            lv_scr_load_anim(scr_white, LV_SCR_LOAD_ANIM_MOVE_LEFT,
                             300, 0, false);
        }
    } else {
        static const char *btns[] = {"重试", ""};
        lv_obj_t *mb;

        lv_textarea_set_text(s_pwd_ta, "");
        mb = lv_msgbox_create(lv_scr_act(), "验证失败",
                             "管理密码错误 请重试", btns, false);
        lv_obj_set_style_text_font(mb, &zh_font, 0);
        lv_obj_set_style_text_font(lv_msgbox_get_btns(mb), &zh_font, 0);
        lv_obj_set_width(mb, 360);
        lv_obj_add_event_cb(mb, pwd_msg_close_cb,
                            LV_EVENT_VALUE_CHANGED, NULL);
        lv_obj_center(mb);
    }
}

/* 通用提示弹窗 */
static void show_tip(const char *title, const char *text)
{
    static const char *btns[] = {"知道了", ""};
    lv_obj_t *mb = lv_msgbox_create(lv_scr_act(), title, text, btns, false);

    lv_obj_set_style_text_font(mb, &zh_font, 0);
    lv_obj_set_style_text_font(lv_msgbox_get_btns(mb), &zh_font, 0);
    lv_obj_set_width(mb, 380);
    lv_obj_add_event_cb(mb, pwd_msg_close_cb, LV_EVENT_VALUE_CHANGED, NULL);
    lv_obj_center(mb);
}

/* ---------- 开门身份验证（工号） ---------- */
static void open_ta_focus_cb(lv_event_t *e)
{
    lv_obj_t *ta = lv_event_get_target(e);
    lv_keyboard_set_textarea(s_open_kb, ta);
    lv_obj_clear_flag(s_open_kb, LV_OBJ_FLAG_HIDDEN);
}

/* 点击"开门"：工号必须已登记，且密码要匹配 */
static void open_ok_cb(lv_event_t *e)
{
    const char *id = lv_textarea_get_text(s_open_ta);
    const char *pwd = lv_textarea_get_text(s_open_pwd_ta);
    char msg[96];

    (void)e;

    if (id[0] == '\0' || pwd[0] == '\0') {
        show_tip("提示", "工号和密码都要填");
        return;
    }

    if (!whitelist_check(id)) {
        door_record_add(id, "屏幕", RES_DENIED);
        snprintf(msg, sizeof(msg), "工号 %s 未登记", id);
        show_tip("无权限", msg);
        lv_textarea_set_text(s_open_pwd_ta, "");
        return;
    }

    if (!whitelist_verify(id, pwd)) {
        door_record_add(id, "屏幕", RES_DENIED);
        show_tip("验证失败", "工号存在 但密码错误");
        lv_textarea_set_text(s_open_pwd_ta, "");
        return;
    }

    /* 登录成功：记住身份，之后开门免输入 */
    snprintf(s_cur_id, sizeof(s_cur_id), "%s", id);
    snprintf(s_cur_name, sizeof(s_cur_name), "%s",
             whitelist_name(id) ? whitelist_name(id) : "-");
    refresh_user();

    door_fsm_request_open_ex(id, "屏幕");
    lv_textarea_set_text(s_open_ta, "");
    lv_textarea_set_text(s_open_pwd_ta, "");
    if (s_open_kb) lv_obj_add_flag(s_open_kb, LV_OBJ_FLAG_HIDDEN);
    lv_scr_load_anim(scr_main, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 0, false);
}

/* 隐藏输入键盘和候选面板 */
static void hide_input(void)
{
    lv_obj_add_flag(s_kb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(lv_ime_pinyin_get_cand_panel(s_ime), LV_OBJ_FLAG_HIDDEN);
}

static void back_white_cb(lv_event_t *e)
{
    (void)e;
    hide_input();
    refresh_white();
    lv_scr_load_anim(scr_white, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 0, false);
}

static void confirm_add_cb(lv_event_t *e)
{
    const char *id, *name, *pwd;
    (void)e;

    id = lv_textarea_get_text(s_id_ta);
    name = lv_textarea_get_text(s_name_ta);
    pwd = lv_textarea_get_text(s_addpwd_ta);
    if (!id || !name || !id[0] || !name[0]) {
        show_tip("提示", "工号和姓名都要填");
        return;
    }

    whitelist_add_full(id, name, pwd);
    door_log_write("白名单新增：工号=%s 姓名=%s 操作人=管理员", id, name);
    lv_textarea_set_text(s_id_ta, "");
    lv_textarea_set_text(s_name_ta, "");
    lv_textarea_set_text(s_addpwd_ta, "");
    hide_input();
    refresh_white();
    lv_scr_load_anim(scr_white, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 0, false);
}

/* 输入框聚焦：把键盘关联到该输入框并弹出 */
static void add_ta_focus_cb(lv_event_t *e)
{
    lv_obj_t *ta = lv_event_get_target(e);

    lv_keyboard_set_textarea(s_kb, ta);
    lv_obj_clear_flag(s_kb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(lv_ime_pinyin_get_cand_panel(s_ime), LV_OBJ_FLAG_HIDDEN);
}

/* ---------- 修改某个工号的开门密码 ---------- */
static void edit_ta_focus_cb(lv_event_t *e)
{
    lv_obj_t *ta = lv_event_get_target(e);

    lv_keyboard_set_textarea(s_edit_kb, ta);
    lv_obj_clear_flag(s_edit_kb, LV_OBJ_FLAG_HIDDEN);
}

static void back_editpwd_cb(lv_event_t *e)
{
    (void)e;
    if (s_edit_kb) lv_obj_add_flag(s_edit_kb, LV_OBJ_FLAG_HIDDEN);
    refresh_white();
    lv_scr_load_anim(scr_white, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 0, false);
}

static void edit_ok_cb(lv_event_t *e)
{
    const char *pwd = lv_textarea_get_text(s_edit_pwd_ta);

    (void)e;

    if (!pwd || !pwd[0]) {
        show_tip("提示", "新密码不能为空");
        return;
    }
    if (whitelist_set_pwd(s_edit_id, pwd) == 0) {
        door_log_write("白名单改密：工号=%s 操作人=管理员", s_edit_id);
        show_tip("已修改", "该工号的开门密码已更新");
    } else {
        show_tip("失败", "工号不存在或写入失败");
    }
    lv_textarea_set_text(s_edit_pwd_ta, "");
    if (s_edit_kb) lv_obj_add_flag(s_edit_kb, LV_OBJ_FLAG_HIDDEN);
}

/* ---------- 修改管理密码 ---------- */
static void to_chgpwd_cb(lv_event_t *e)
{
    (void)e;
    lv_textarea_set_text(s_old_ta, "");
    lv_textarea_set_text(s_new_ta, "");
    if (s_chg_kb) lv_obj_add_flag(s_chg_kb, LV_OBJ_FLAG_HIDDEN);
    lv_scr_load_anim(scr_chgpwd, LV_SCR_LOAD_ANIM_MOVE_LEFT, 300, 0, false);
}

static void chg_ta_focus_cb(lv_event_t *e)
{
    lv_obj_t *ta = lv_event_get_target(e);

    lv_keyboard_set_textarea(s_chg_kb, ta);
    lv_obj_clear_flag(s_chg_kb, LV_OBJ_FLAG_HIDDEN);
}

static void back_chgpwd_cb(lv_event_t *e)
{
    (void)e;
    if (s_chg_kb) lv_obj_add_flag(s_chg_kb, LV_OBJ_FLAG_HIDDEN);
    lv_scr_load_anim(scr_white, LV_SCR_LOAD_ANIM_MOVE_RIGHT, 300, 0, false);
}

static void chg_ok_cb(lv_event_t *e)
{
    const char *oldp = lv_textarea_get_text(s_old_ta);
    const char *newp = lv_textarea_get_text(s_new_ta);

    (void)e;

    if (!oldp || !oldp[0] || !newp || !newp[0]) {
        show_tip("提示", "旧密码和新密码都要填");
        return;
    }
    if (strlen(newp) < 6) {
        show_tip("提示", "新密码至少 6 位");
        return;
    }
    if (admin_change_pwd(oldp, newp) == 0) {
        show_tip("成功", "管理密码已修改");
        lv_textarea_set_text(s_old_ta, "");
        lv_textarea_set_text(s_new_ta, "");
        if (s_chg_kb) lv_obj_add_flag(s_chg_kb, LV_OBJ_FLAG_HIDDEN);
    } else {
        show_tip("失败", "旧密码错误 或 新密码不合规");
        lv_textarea_set_text(s_old_ta, "");
    }
}
