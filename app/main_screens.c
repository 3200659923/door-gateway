/* ---------- 各屏幕构建 ---------- */
static void build_main(void)
{
    lv_obj_t *topbar;
    lv_obj_t *btn_record, *rec_lbl, *btn_white, *wl_lbl;
    lv_obj_t *btn_logout, *lo_lbl, *btn_remote, *rm_lbl;

    scr_main = make_screen();
    lv_obj_clear_flag(scr_main, LV_OBJ_FLAG_SCROLLABLE);

    topbar = lv_obj_create(scr_main);
    lv_obj_set_size(topbar, 800, 60);
    lv_obj_align(topbar, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(topbar, lv_color_hex(C_BAR), 0);
    lv_obj_set_style_radius(topbar, 0, 0);
    lv_obj_set_style_border_color(topbar, lv_color_hex(C_CYAN), 0);
    lv_obj_set_style_border_width(topbar, 2, 0);
    lv_obj_set_style_border_side(topbar, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_clear_flag(topbar, LV_OBJ_FLAG_SCROLLABLE);

    s_time_label = lv_label_create(topbar);
    lv_label_set_text(s_time_label, "--");
    lv_obj_set_style_text_color(s_time_label, lv_color_hex(C_TEXT), 0);
    lv_obj_align(s_time_label, LV_ALIGN_LEFT_MID, 15, 0);
    s_state_label = lv_label_create(topbar);
    lv_obj_align(s_state_label, LV_ALIGN_CENTER, 0, 0);
    s_net_label = lv_label_create(topbar);
    lv_obj_align(s_net_label, LV_ALIGN_RIGHT_MID, -15, 0);

    /* 联动主按钮：青色竖向渐变 + 发光 */
    s_main_btn = lv_btn_create(scr_main);
    lv_obj_set_size(s_main_btn, 260, 170);
    lv_obj_align(s_main_btn, LV_ALIGN_CENTER, 0, -20);
    lv_obj_set_style_bg_color(s_main_btn, lv_color_hex(C_CYAN), 0);
    lv_obj_set_style_bg_grad_color(s_main_btn, lv_color_hex(C_BLUE), 0);
    lv_obj_set_style_bg_grad_dir(s_main_btn, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_radius(s_main_btn, 18, 0);
    lv_obj_set_style_border_color(s_main_btn, lv_color_hex(0x9AEFFF), 0);
    lv_obj_set_style_border_width(s_main_btn, 1, 0);
    tech_glow(s_main_btn, lv_color_hex(C_CYAN), 25);
    lv_obj_add_event_cb(s_main_btn, main_btn_cb, LV_EVENT_CLICKED, NULL);
    s_main_btn_lbl = lv_label_create(s_main_btn);
    lv_label_set_text(s_main_btn_lbl, "开门");
    lv_obj_set_style_text_color(s_main_btn_lbl, lv_color_hex(0x04121D), 0);
    lv_obj_center(s_main_btn_lbl);

    /* 当前用户提示 */
    s_user_label = lv_label_create(scr_main);
    lv_obj_align(s_user_label, LV_ALIGN_TOP_MID, 0, 100);
    refresh_user();

    /* 从机在线 / 门磁状态（右上角） */
    s_slave_label = lv_label_create(scr_main);
    lv_label_set_text(s_slave_label, "从机-- 门磁--");
    lv_obj_set_style_text_color(s_slave_label, lv_color_hex(C_SUB), 0);
    lv_obj_align(s_slave_label, LV_ALIGN_TOP_RIGHT, -15, 100);

    btn_record = lv_btn_create(scr_main);
    lv_obj_set_size(btn_record, 186, 80);
    lv_obj_align(btn_record, LV_ALIGN_BOTTOM_MID, -291, -25);
    tech_outline_btn(btn_record, C_CYAN);
    lv_obj_add_event_cb(btn_record, to_record_cb, LV_EVENT_CLICKED, NULL);
    rec_lbl = lv_label_create(btn_record);
    lv_label_set_text(rec_lbl, "开门记录");
    lv_obj_set_style_text_color(rec_lbl, lv_color_hex(C_CYAN), 0);
    lv_obj_center(rec_lbl);

    /* 远程开门：模拟上位机下发指令，需管理员密码 */
    btn_remote = lv_btn_create(scr_main);
    lv_obj_set_size(btn_remote, 186, 80);
    lv_obj_align(btn_remote, LV_ALIGN_BOTTOM_MID, -97, -25);
    tech_outline_btn(btn_remote, C_ORANGE);
    lv_obj_add_event_cb(btn_remote, to_remote_cb, LV_EVENT_CLICKED, NULL);
    rm_lbl = lv_label_create(btn_remote);
    lv_label_set_text(rm_lbl, "远程开门");
    lv_obj_set_style_text_color(rm_lbl, lv_color_hex(C_ORANGE), 0);
    lv_obj_center(rm_lbl);

    btn_white = lv_btn_create(scr_main);
    lv_obj_set_size(btn_white, 186, 80);
    lv_obj_align(btn_white, LV_ALIGN_BOTTOM_MID, 97, -25);
    tech_outline_btn(btn_white, C_BLUE);
    lv_obj_add_event_cb(btn_white, to_white_cb, LV_EVENT_CLICKED, NULL);
    wl_lbl = lv_label_create(btn_white);
    lv_label_set_text(wl_lbl, "白名单管理");
    lv_obj_set_style_text_color(wl_lbl, lv_color_hex(C_BLUE), 0);
    lv_obj_center(wl_lbl);

    /* 退出登录 */
    btn_logout = lv_btn_create(scr_main);
    lv_obj_set_size(btn_logout, 186, 80);
    lv_obj_align(btn_logout, LV_ALIGN_BOTTOM_MID, 291, -25);
    tech_outline_btn(btn_logout, C_RED);
    lv_obj_add_event_cb(btn_logout, logout_cb, LV_EVENT_CLICKED, NULL);
    lo_lbl = lv_label_create(btn_logout);
    lv_label_set_text(lo_lbl, "退出登录");
    lv_obj_set_style_text_color(lo_lbl, lv_color_hex(C_RED), 0);
    lv_obj_center(lo_lbl);
}


static void build_record(void)
{
    lv_obj_t *back, *clr_btn, *clr_lbl;

    scr_record = make_screen();
    back = make_topbar(scr_record, "开门记录");
    lv_obj_add_event_cb(back, back_main_cb, LV_EVENT_CLICKED, NULL);

    rec_list = lv_obj_create(scr_record);
    lv_obj_set_size(rec_list, 800, 350);
    lv_obj_align(rec_list, LV_ALIGN_TOP_MID, 0, 60);
    style_list(rec_list);

    /* 清空记录 */
    clr_btn = lv_btn_create(scr_record);
    lv_obj_set_size(clr_btn, 760, 56);
    lv_obj_align(clr_btn, LV_ALIGN_BOTTOM_MID, 0, -10);
    tech_outline_btn(clr_btn, C_RED);
    lv_obj_add_event_cb(clr_btn, to_clear_rec_cb, LV_EVENT_CLICKED, NULL);
    clr_lbl = lv_label_create(clr_btn);
    lv_label_set_text(clr_lbl, "清空记录");
    lv_obj_set_style_text_color(clr_lbl, lv_color_hex(C_RED), 0);
    lv_obj_center(clr_lbl);
}

static void build_white(void)
{
    lv_obj_t *back, *add_btn, *add_lbl, *chg_btn, *chg_lbl;

    scr_white = make_screen();
    back = make_topbar(scr_white, "白名单管理");
    lv_obj_add_event_cb(back, back_main_cb, LV_EVENT_CLICKED, NULL);

    white_list = lv_obj_create(scr_white);
    lv_obj_set_size(white_list, 800, 330);
    lv_obj_align(white_list, LV_ALIGN_TOP_MID, 0, 60);
    style_list(white_list);

    add_btn = lv_btn_create(scr_white);
    lv_obj_set_size(add_btn, 370, 70);
    lv_obj_align(add_btn, LV_ALIGN_BOTTOM_MID, -190, -10);
    tech_outline_btn(add_btn, C_GREEN);
    lv_obj_add_event_cb(add_btn, to_add_cb, LV_EVENT_CLICKED, NULL);
    add_lbl = lv_label_create(add_btn);
    lv_label_set_text(add_lbl, "添加");
    lv_obj_set_style_text_color(add_lbl, lv_color_hex(C_GREEN), 0);
    lv_obj_center(add_lbl);

    /* 修改管理密码 */
    chg_btn = lv_btn_create(scr_white);
    lv_obj_set_size(chg_btn, 370, 70);
    lv_obj_align(chg_btn, LV_ALIGN_BOTTOM_MID, 190, -10);
    tech_outline_btn(chg_btn, C_SUB);
    lv_obj_add_event_cb(chg_btn, to_chgpwd_cb, LV_EVENT_CLICKED, NULL);
    chg_lbl = lv_label_create(chg_btn);
    lv_label_set_text(chg_lbl, "改管理密码");
    lv_obj_set_style_text_color(chg_lbl, lv_color_hex(C_SUB), 0);
    lv_obj_center(chg_lbl);
}

static void build_add(void)
{
    lv_obj_t *back, *ok_btn, *ok_lbl;

    scr_add = make_screen();
    back = make_topbar(scr_add, "添加白名单");
    lv_obj_add_event_cb(back, back_white_cb, LV_EVENT_CLICKED, NULL);

    s_id_ta = lv_textarea_create(scr_add);
    tech_textarea(s_id_ta);
    lv_textarea_set_one_line(s_id_ta, true);
    lv_textarea_set_placeholder_text(s_id_ta, "工号");
    lv_textarea_set_max_length(s_id_ta, 20);
    lv_obj_set_size(s_id_ta, 720, 46);
    lv_obj_align(s_id_ta, LV_ALIGN_TOP_MID, 0, 64);
    lv_obj_add_event_cb(s_id_ta, add_ta_focus_cb, LV_EVENT_FOCUSED, NULL);

    s_name_ta = lv_textarea_create(scr_add);
    tech_textarea(s_name_ta);
    lv_textarea_set_one_line(s_name_ta, true);
    lv_textarea_set_placeholder_text(s_name_ta, "姓名");
    lv_textarea_set_max_length(s_name_ta, 20);
    lv_obj_set_size(s_name_ta, 720, 46);
    lv_obj_align(s_name_ta, LV_ALIGN_TOP_MID, 0, 114);
    lv_obj_add_event_cb(s_name_ta, add_ta_focus_cb, LV_EVENT_FOCUSED, NULL);

    /* 开门密码：默认 123456 可改 */
    s_addpwd_ta = lv_textarea_create(scr_add);
    tech_textarea(s_addpwd_ta);
    lv_textarea_set_one_line(s_addpwd_ta, true);
    lv_textarea_set_placeholder_text(s_addpwd_ta, "开门密码 留空默认 123456");
    lv_textarea_set_max_length(s_addpwd_ta, 20);
    lv_obj_set_size(s_addpwd_ta, 720, 46);
    lv_obj_align(s_addpwd_ta, LV_ALIGN_TOP_MID, 0, 164);
    lv_obj_add_event_cb(s_addpwd_ta, add_ta_focus_cb, LV_EVENT_FOCUSED, NULL);

    ok_btn = lv_btn_create(scr_add);
    lv_obj_set_size(ok_btn, 180, 44);
    lv_obj_align(ok_btn, LV_ALIGN_TOP_MID, 0, 214);
    tech_outline_btn(ok_btn, C_GREEN);
    lv_obj_add_event_cb(ok_btn, confirm_add_cb, LV_EVENT_CLICKED, NULL);
    ok_lbl = lv_label_create(ok_btn);
    lv_label_set_text(ok_lbl, "确认");
    lv_obj_set_style_text_color(ok_lbl, lv_color_hex(C_GREEN), 0);
    lv_obj_center(ok_lbl);

    /* 临时激活 scr_add，确保候选面板挂到本屏幕 */
    lv_disp_load_scr(scr_add);

    /* 拼音输入法控制器 + 键盘 */
    s_ime = lv_ime_pinyin_create(scr_add);
    s_kb = lv_keyboard_create(scr_add);
    lv_ime_pinyin_set_keyboard(s_ime, s_kb);

    /* 键盘用 montserrat：字母和特殊符号都正常 */
    lv_obj_set_style_text_font(s_kb, &lv_font_montserrat_14, 0);
    lv_obj_set_size(s_kb, 800, 215);
    lv_obj_align(s_kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_add_flag(s_kb, LV_OBJ_FLAG_HIDDEN);

    /* 候选面板用中文字体 */
    lv_obj_set_style_text_font(lv_ime_pinyin_get_cand_panel(s_ime),
                               &zh_font, 0);
}

/* 管理员密码验证页：进门禁白名单管理之前的一道关 */
static void build_pwd(void)
{
    lv_obj_t *back, *ok_btn, *ok_lbl, *tip;

    scr_pwd = make_screen();
    back = make_topbar(scr_pwd, "管理员验证");
    lv_obj_add_event_cb(back, back_pwd_cb, LV_EVENT_CLICKED, NULL);

    tip = lv_label_create(scr_pwd);
    lv_label_set_text(tip, "请输入管理密码");
    lv_obj_set_style_text_color(tip, lv_color_hex(C_SUB), 0);
    lv_obj_align(tip, LV_ALIGN_TOP_MID, 0, 76);

    s_pwd_ta = lv_textarea_create(scr_pwd);
    tech_textarea(s_pwd_ta);
    lv_textarea_set_one_line(s_pwd_ta, true);
    lv_textarea_set_password_mode(s_pwd_ta, true);   /* 显示为圆点 */
    lv_textarea_set_max_length(s_pwd_ta, 31);
    lv_textarea_set_placeholder_text(s_pwd_ta, "密码");
    lv_obj_set_size(s_pwd_ta, 420, 56);
    lv_obj_align(s_pwd_ta, LV_ALIGN_TOP_MID, 0, 122);

    ok_btn = lv_btn_create(scr_pwd);
    lv_obj_set_size(ok_btn, 160, 56);
    lv_obj_align(ok_btn, LV_ALIGN_TOP_MID, 0, 192);
    tech_outline_btn(ok_btn, C_GREEN);
    lv_obj_add_event_cb(ok_btn, pwd_ok_cb, LV_EVENT_CLICKED, NULL);
    ok_lbl = lv_label_create(ok_btn);
    lv_label_set_text(ok_lbl, "确认");
    lv_obj_set_style_text_color(ok_lbl, lv_color_hex(C_GREEN), 0);
    lv_obj_center(ok_lbl);

    /* 键盘：默认隐藏，点输入框才弹出 */
    s_pwd_kb = lv_keyboard_create(scr_pwd);
    lv_obj_set_style_text_font(s_pwd_kb, &lv_font_montserrat_14, 0);
    lv_obj_set_size(s_pwd_kb, 800, 215);
    lv_obj_align(s_pwd_kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_add_flag(s_pwd_kb, LV_OBJ_FLAG_HIDDEN);

    /* 键盘已就绪，再挂焦点回调 */
    lv_obj_add_event_cb(s_pwd_ta, pwd_ta_focus_cb, LV_EVENT_FOCUSED, NULL);
}

/* 修改某个工号的开门密码：工号由上一步点选带入 */
static void build_editpwd(void)
{
    lv_obj_t *back, *ok_btn, *ok_lbl;

    scr_editpwd = make_screen();
    back = make_topbar(scr_editpwd, "修改开门密码");
    lv_obj_add_event_cb(back, back_editpwd_cb, LV_EVENT_CLICKED, NULL);

    s_edit_id_label = lv_label_create(scr_editpwd);
    lv_label_set_text(s_edit_id_label, "工号");
    lv_obj_set_style_text_color(s_edit_id_label, lv_color_hex(C_SUB), 0);
    lv_obj_align(s_edit_id_label, LV_ALIGN_TOP_MID, 0, 78);

    s_edit_pwd_ta = lv_textarea_create(scr_editpwd);
    tech_textarea(s_edit_pwd_ta);
    lv_textarea_set_one_line(s_edit_pwd_ta, true);
    lv_textarea_set_max_length(s_edit_pwd_ta, 20);
    lv_textarea_set_placeholder_text(s_edit_pwd_ta, "新开门密码");
    lv_obj_set_size(s_edit_pwd_ta, 460, 52);
    lv_obj_align(s_edit_pwd_ta, LV_ALIGN_TOP_MID, 0, 122);

    ok_btn = lv_btn_create(scr_editpwd);
    lv_obj_set_size(ok_btn, 180, 52);
    lv_obj_align(ok_btn, LV_ALIGN_TOP_MID, 0, 186);
    tech_outline_btn(ok_btn, C_GREEN);
    lv_obj_add_event_cb(ok_btn, edit_ok_cb, LV_EVENT_CLICKED, NULL);
    ok_lbl = lv_label_create(ok_btn);
    lv_label_set_text(ok_lbl, "确认修改");
    lv_obj_set_style_text_color(ok_lbl, lv_color_hex(C_GREEN), 0);
    lv_obj_center(ok_lbl);

    s_edit_kb = lv_keyboard_create(scr_editpwd);
    lv_obj_set_style_text_font(s_edit_kb, &lv_font_montserrat_14, 0);
    lv_obj_set_size(s_edit_kb, 800, 215);
    lv_obj_align(s_edit_kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_add_flag(s_edit_kb, LV_OBJ_FLAG_HIDDEN);

    lv_obj_add_event_cb(s_edit_pwd_ta, edit_ta_focus_cb, LV_EVENT_FOCUSED, NULL);
}

/* 修改管理密码：旧密码 + 新密码 */
static void build_chgpwd(void)
{
    lv_obj_t *back, *ok_btn, *ok_lbl, *tip;

    scr_chgpwd = make_screen();
    back = make_topbar(scr_chgpwd, "修改管理密码");
    lv_obj_add_event_cb(back, back_chgpwd_cb, LV_EVENT_CLICKED, NULL);

    tip = lv_label_create(scr_chgpwd);
    lv_label_set_text(tip, "先验旧密码，再设新密码");
    lv_obj_set_style_text_color(tip, lv_color_hex(C_SUB), 0);
    lv_obj_align(tip, LV_ALIGN_TOP_MID, 0, 72);

    s_old_ta = lv_textarea_create(scr_chgpwd);
    tech_textarea(s_old_ta);
    lv_textarea_set_one_line(s_old_ta, true);
    lv_textarea_set_password_mode(s_old_ta, true);
    lv_textarea_set_max_length(s_old_ta, 31);
    lv_textarea_set_placeholder_text(s_old_ta, "旧管理密码");
    lv_obj_set_size(s_old_ta, 460, 50);
    lv_obj_align(s_old_ta, LV_ALIGN_TOP_MID, 0, 112);

    s_new_ta = lv_textarea_create(scr_chgpwd);
    tech_textarea(s_new_ta);
    lv_textarea_set_one_line(s_new_ta, true);
    lv_textarea_set_password_mode(s_new_ta, true);
    lv_textarea_set_max_length(s_new_ta, 31);
    lv_textarea_set_placeholder_text(s_new_ta, "新密码 至少 6 位");
    lv_obj_set_size(s_new_ta, 460, 50);
    lv_obj_align(s_new_ta, LV_ALIGN_TOP_MID, 0, 170);

    ok_btn = lv_btn_create(scr_chgpwd);
    lv_obj_set_size(ok_btn, 180, 50);
    lv_obj_align(ok_btn, LV_ALIGN_TOP_MID, 0, 232);
    tech_outline_btn(ok_btn, C_GREEN);
    lv_obj_add_event_cb(ok_btn, chg_ok_cb, LV_EVENT_CLICKED, NULL);
    ok_lbl = lv_label_create(ok_btn);
    lv_label_set_text(ok_lbl, "确认");
    lv_obj_set_style_text_color(ok_lbl, lv_color_hex(C_GREEN), 0);
    lv_obj_center(ok_lbl);

    s_chg_kb = lv_keyboard_create(scr_chgpwd);
    lv_obj_set_style_text_font(s_chg_kb, &lv_font_montserrat_14, 0);
    lv_obj_set_size(s_chg_kb, 800, 215);
    lv_obj_align(s_chg_kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_add_flag(s_chg_kb, LV_OBJ_FLAG_HIDDEN);

    lv_obj_add_event_cb(s_old_ta, chg_ta_focus_cb, LV_EVENT_FOCUSED, NULL);
    lv_obj_add_event_cb(s_new_ta, chg_ta_focus_cb, LV_EVENT_FOCUSED, NULL);
}

/* 开门身份验证页：工号 + 密码，双因子校验 */
static void build_open(void)
{
    lv_obj_t *back, *ok_btn, *ok_lbl, *tip;

    scr_open = make_screen();
    back = make_topbar(scr_open, "身份验证");
    lv_obj_add_event_cb(back, back_main_cb, LV_EVENT_CLICKED, NULL);

    tip = lv_label_create(scr_open);
    lv_label_set_text(tip, "工号 + 密码");
    lv_obj_set_style_text_color(tip, lv_color_hex(C_SUB), 0);
    lv_obj_align(tip, LV_ALIGN_TOP_MID, 0, 66);

    s_open_ta = lv_textarea_create(scr_open);
    tech_textarea(s_open_ta);
    lv_textarea_set_one_line(s_open_ta, true);
    lv_textarea_set_max_length(s_open_ta, 20);
    lv_textarea_set_placeholder_text(s_open_ta, "工号 1001");
    lv_obj_set_size(s_open_ta, 420, 50);
    lv_obj_align(s_open_ta, LV_ALIGN_TOP_MID, 0, 94);

    s_open_pwd_ta = lv_textarea_create(scr_open);
    tech_textarea(s_open_pwd_ta);
    lv_textarea_set_one_line(s_open_pwd_ta, true);
    lv_textarea_set_password_mode(s_open_pwd_ta, true);
    lv_textarea_set_max_length(s_open_pwd_ta, 20);
    lv_textarea_set_placeholder_text(s_open_pwd_ta, "开门密码");
    lv_obj_set_size(s_open_pwd_ta, 420, 50);
    lv_obj_align(s_open_pwd_ta, LV_ALIGN_TOP_MID, 0, 152);

    ok_btn = lv_btn_create(scr_open);
    lv_obj_set_size(ok_btn, 180, 50);
    lv_obj_align(ok_btn, LV_ALIGN_TOP_MID, 0, 210);
    tech_outline_btn(ok_btn, C_GREEN);
    lv_obj_add_event_cb(ok_btn, open_ok_cb, LV_EVENT_CLICKED, NULL);
    ok_lbl = lv_label_create(ok_btn);
    lv_label_set_text(ok_lbl, "开门");
    lv_obj_set_style_text_color(ok_lbl, lv_color_hex(C_GREEN), 0);
    lv_obj_center(ok_lbl);

    /* 一个键盘，点哪个框就绑哪个 */
    s_open_kb = lv_keyboard_create(scr_open);
    lv_obj_set_style_text_font(s_open_kb, &lv_font_montserrat_14, 0);
    lv_obj_set_size(s_open_kb, 800, 215);
    lv_obj_align(s_open_kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_add_flag(s_open_kb, LV_OBJ_FLAG_HIDDEN);

    lv_obj_add_event_cb(s_open_ta, open_ta_focus_cb, LV_EVENT_FOCUSED, NULL);
    lv_obj_add_event_cb(s_open_pwd_ta, open_ta_focus_cb,
                        LV_EVENT_FOCUSED, NULL);
}

/* ---------- 定时器 ---------- */
static void fast_timer_cb(lv_timer_t *t)
{
    (void)t;
    door_fsm_tick();

    /* 门超时未关：弹一次告警窗（take 之后自动清零） */
    if (door_fsm_take_alarm())
        show_tip("门未关闭告警", "门已开启超过 30 秒未关闭\n请立即关门");
}

static void slow_timer_cb(lv_timer_t *t)
{
    char buf[40], buf2[48];
    time_t now;
    struct tm *ti;
    (void)t;

    now = time(NULL);
    ti = localtime(&now);
    snprintf(buf, sizeof(buf), "%04d-%02d-%02d %02d:%02d:%02d",
             ti->tm_year + 1900, ti->tm_mon + 1, ti->tm_mday,
             ti->tm_hour, ti->tm_min, ti->tm_sec);
    lv_label_set_text(s_time_label, buf);

    switch (door_fsm_get_state()) {
    case 0:
        lv_label_set_text(s_state_label, "已关锁");
        lv_obj_set_style_text_color(s_state_label, lv_color_hex(C_CYAN), 0);
        break;
    case 1:
        lv_label_set_text(s_state_label, "已开锁");
        lv_obj_set_style_text_color(s_state_label, lv_color_hex(C_GREEN), 0);
        break;
    default:
        lv_label_set_text(s_state_label, "告警");
        lv_obj_set_style_text_color(s_state_label, lv_color_hex(C_RED), 0);
        break;
    }
    if (door_fsm_get_state() == 0)
        lv_label_set_text(s_main_btn_lbl, "开门");
    else
        lv_label_set_text(s_main_btn_lbl, "关门");

    if (net_server_is_connected()) {
        lv_label_set_text(s_net_label, "在线");
        lv_obj_set_style_text_color(s_net_label, lv_color_hex(C_GREEN), 0);
    } else {
        lv_label_set_text(s_net_label, "未连接");
        lv_obj_set_style_text_color(s_net_label, lv_color_hex(C_SUB), 0);
    }

    /* 从机串口链路 + 门磁实际状态 */
    if (s_slave_label) {
        if (door_slave_online()) {
            snprintf(buf2, sizeof(buf2), "从机在线 门磁%s",
                     door_hw_state() ? "开" : "关");
            lv_obj_set_style_text_color(s_slave_label,
                                        lv_color_hex(C_GREEN), 0);
        } else {
            snprintf(buf2, sizeof(buf2), "从机离线 门磁-");
            lv_obj_set_style_text_color(s_slave_label,
                                        lv_color_hex(C_RED), 0);
        }
        lv_label_set_text(s_slave_label, buf2);
    }
}

int main(void)
{
    /* 板子默认按 UTC 显示，比北京时间慢 8 小时。
     * 用 POSIX TZ 串 CST-8 指定东八区（不依赖 /usr/share/zoneinfo）。 */
    setenv("TZ", "CST-8", 1);
    tzset();

    if (lv_port_init() != 0) return -1;
    fix_clock();
    door_fsm_init();
    admin_init("admin.cfg");      /* 管理员密码：默认 123456 */
    net_server_start();

    build_main();
    build_record();
    build_white();
    build_add();
    build_pwd();
    build_open();
    build_editpwd();
    build_chgpwd();

    lv_disp_load_scr(scr_main);
    slow_timer_cb(NULL);

    lv_timer_create(fast_timer_cb, 100, NULL);
    lv_timer_create(slow_timer_cb, 1000, NULL);

    while (1) {
        lv_timer_handler();
        lv_tick_inc(5);
        usleep(5000);
    }
    return 0;
}
