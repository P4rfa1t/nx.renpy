/* The library in its two layouts (Row, Grid) and the + menu,
 * whose sliding panel the picture page reuses. */
#include "ui_internal.h"

static const hint menu_hints[] = { { RSL_ACT_CONFIRM, -1, "选择" }, { RSL_ACT_BACK, -1, "关闭" } };

static const hint shortcut_hints[] = {
    { RSL_ACT_LEFT, RSL_ACT_RIGHT, "选择" }, { RSL_ACT_CONFIRM, -1, "确定" }, { RSL_ACT_BACK, -1, "退出" },
};

static const char *const menu_text[MENU_COUNT][2] = {
    { "通过 Wi-Fi 添加游戏", "从导入器接收游戏" },
    { "通过 USB 添加游戏", "使用 MTP 从导入器接收游戏" },
    { "手柄设置", "按键、摇杆、重复速度" },
    { "布局", NULL },   /* subtitle: the current settings */
    { "游戏指南", "按键、完整内存、添加游戏" },
    { "退出到 Homebrew Menu", "关闭加载器" },
};

static int banner(lv_obj_t *s, int y, uint32_t color, const char *text)
{
    lv_obj_set_pos(pill(s, color, text), MARGIN, y + 14);
    return y + 14 + lv_font_get_line_height(f_s) + 22;
}

static const char *accent_name(void)
{
    for (int i = 0; i < ACCENT_PRESETS; i++)
        if (presets[i].rgb == g.accent)
            return presets[i].name;
    return rsl_ui_tr("自定义");
}

/* A panel that slides in from the right over s: a title, n entries of a name
 * and a line under it (entry dyn's line is dyn_sub), the help at the bottom.
 * g.menu_open shows it, g.menu_sel is the focused entry. */
void side_menu(lv_obj_t *s, const char *title, const char *const (*text)[2], int n, int dyn,
                      const char *dyn_sub)
{
    u.menu = overlay(s);
    lv_obj_t *p = flex(u.menu, LV_FLEX_FLOW_COLUMN, 4);
    u.menu_panel = p;
    lv_obj_add_style(p, &st_card, 0);
    lv_obj_set_style_radius(p, 0, 0);
    lv_obj_set_style_pad_hor(p, 28 - ROOM, 0);
    lv_obj_set_style_pad_ver(p, 24, 0);
    lv_obj_set_size(p, 460, H);
    lv_obj_align(p, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_obj_set_clickable(p, true);   /* a tap on the panel is not one beside it */
    lv_obj_set_click_focusable(p, false);
    lv_obj_set_style_pad_hor(label(p, f_l, TEXT, title), ROOM, 0);
    /* The items scroll when they do not fit (the console's font is taller);
     * the help stays at the bottom under a rule. */
    lv_obj_t *list = flex(p, LV_FLEX_FLOW_COLUMN, 4);
    lv_obj_set_width(list, lv_pct(100));
    lv_obj_set_flex_grow(list, 1);
    scrolls(list, LV_DIR_VER);
    lv_obj_set_style_pad_all(list, ROOM, 0);   /* the focus outline */
    for (int i = 0; i < n; i++) {
        lv_obj_t *row = flex(list, LV_FLEX_FLOW_COLUMN, 4);
        lv_obj_set_width(row, lv_pct(100));
        lv_obj_add_style(row, &st_row, 0);
        lv_obj_set_style_pad_ver(row, 7, 0);
        focusable(row, NULL);
        lv_obj_add_style(row, &st_focus_fill, LV_STATE_FOCUSED);
        focus_text(row, label(row, f_m, TEXT, text[i][0]));
        /* Full width, so the subtitle wraps instead of running past the
         * panel with the console's wider font (hardware run 28). */
        lv_obj_set_width(label(row, f_s, DIM, i == dyn ? dyn_sub : text[i][1]), lv_pct(100));
        u.menu_items[i] = row;
    }
    lv_obj_t *foot = box(p);
    lv_obj_set_width(foot, lv_pct(100));
    lv_obj_set_style_pad_hor(foot, ROOM, 0);
    lv_obj_t *bar = flex(foot, LV_FLEX_FLOW_ROW, 28);
    lv_obj_set_width(bar, lv_pct(100));
    lv_obj_set_style_border_side(bar, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_border_width(bar, 1, 0);
    lv_obj_set_style_border_color(bar, lv_color_hex(LINE), 0);
    lv_obj_set_style_pad_top(bar, 20, 0);
    hints(bar, HINTS(menu_hints));
}

static void build_menu(lv_obj_t *s)
{
    char sub[80];
    snprintf(sub, sizeof sub, "%s, %s", rsl_ui_tr(layout_name[g.layout]), rsl_ui_tr(accent_name()));
    side_menu(s, rsl_ui_tr("菜单"), menu_text, MENU_COUNT, MENU_LAYOUT, sub);
}

static void build_grid(lv_obj_t *s, int y)
{
    lv_obj_t *grid = scroller(s, y);
    lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_column(grid, GAP, 0);
    lv_obj_set_style_pad_row(grid, 24, 0);
    for (int i = 0; i < g.game_count; i++) {
        lv_obj_t *tile = flex(grid, LV_FLEX_FLOW_COLUMN, 10);
        lv_obj_set_width(tile, COVER_W);
        make_room(tile);
        lv_obj_set_state_trickle(tile, true);
        u.covers[i] = cover(tile, i, COVER_W, COVER_H, thumb[i]);
        focusable(u.covers[i], &st_grow);
        lv_obj_t *t = label(tile, f_s, DIM, title_of(i));
        lv_obj_set_width(t, COVER_W);
        lv_label_set_long_mode(t, LV_LABEL_LONG_MODE_DOTS);
        lv_obj_add_style(t, &st_title_focus, LV_STATE_FOCUSED);
        u.items[i] = tile;
    }
    u.count = g.game_count;
}

/* The manifest status as a coloured pill (only shown for ZIP or unsupported games). */
void status_pill(lv_obj_t *parent, const struct game_info *gi)
{
    if (gi->is_zip)
        pill(parent, AMBER, rsl_ui_tr("ZIP 待解压"));
    else if (!strcmp(gi->state, "unsupported"))
        pill(parent, RED, "不支持");
}

/* Row layout: what the focused game is. Rebuilt when the
 * focus moves, never on other frames. */
void row_info(void)
{
    int i = g.sel;
    const struct game_info *gi = &g.info[i];
    char buf[200];
    u.info_sel = i;
    lv_obj_clean(u.info);
    lv_obj_t *t = label(u.info, f_hero, TEXT, title_of(i));
    lv_obj_set_width(t, lv_pct(100));
    lv_label_set_long_mode(t, LV_LABEL_LONG_MODE_DOTS);
    lv_obj_t *meta = flex(u.info, LV_FLEX_FLOW_ROW, 10);
    status_pill(meta, gi);
    if (gi->is_zip) {
        snprintf(buf, sizeof buf, "%.1f MB", (double)gi->zip_size / 1e6);
        pill(meta, DIM, buf);
    } else {
        snprintf(buf, sizeof buf, "Ren'Py %s", gi->renpy[0] ? gi->renpy : rsl_ui_tr("未知"));
        pill(meta, DIM, buf);
    }
    const char *note = NULL;
    uint32_t color = AMBER;
    if (gi->is_zip) {
        note = rsl_ui_tr("首次运行将自动解压、处理中文路径并识别版本（完成后自动清理原压缩包）。");
        color = DIM;
    } else if (!g.game_ok[i] || gi->problem[0]) {
        snprintf(buf, sizeof buf, rsl_ui_tr("无法启动：%s"), g.game_ok[i] ? gi->problem : rsl_ui_tr("内部没有 game/ 文件夹"));
        note = buf;
        color = RED;
    } else if (gi->issues) {
        snprintf(buf, sizeof buf, gi->issues == 1 ? rsl_ui_tr("1 条性能问题：详见详情") :
                 rsl_ui_tr("%d 条性能问题：详见详情"), gi->issues);
        note = buf;
    } else if (gi->recompile) {
        note = "Ren'Py 7 游戏，已为 Ren'Py 8 重新编译。实验性。";
    }
    if (note) {
        lv_obj_t *n = label(u.info, f_m, color, note);
        lv_obj_set_width(n, lv_pct(100));
        lv_label_set_long_mode(n, LV_LABEL_LONG_MODE_DOTS);
    }
}

/* One line of covers scrolling sideways, top at y; the focused game's
 * details go in u.info, which the caller places. */
static void build_row(lv_obj_t *s, int y, lv_style_t *grow)
{
    lv_obj_t *row = lv_obj_create(s);
    scrolls(row, LV_DIR_HOR);
    lv_obj_set_pos(row, MARGIN - ROW_ROOM, y);
    lv_obj_set_size(row, W - 2 * (MARGIN - ROW_ROOM), COVER_H + 2 * ROW_ROOM);
    lv_obj_set_style_pad_all(row, ROW_ROOM, 0);
    lv_obj_set_style_pad_column(row, ROW_GAP, 0);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    for (int i = 0; i < g.game_count; i++) {
        u.covers[i] = u.items[i] = cover(row, i, COVER_W, COVER_H, thumb[i]);
        focusable(u.covers[i], grow);
    }
    u.count = g.game_count;
    u.info = flex(s, LV_FLEX_FLOW_COLUMN, 12);
    lv_obj_set_width(u.info, W - 2 * MARGIN);
}

static void sync_library_dialog(int kind)
{
    char text[640];
    if (kind == DLG_APPLET_DONE) {
        set_text(u.dialog_title, rsl_ui_tr("已创建桌面快捷方式"));
        lv_obj_set_style_text_color(u.dialog_title, lv_color_hex(GREEN), 0);
        lv_label_set_text(u.dialog_body,
            rsl_ui_tr("nx.renpy 桌面快捷方式已安装成功。\n\n"
                      "请退出本程序，返回 Switch HOME 桌面点击 nx.renpy 图标，即可以完整内存模式运行。"));
        lv_obj_set_hidden(u.dialog_btn[SC_EXIT], true);
        set_text(u.dialog_btn[0], rsl_ui_tr("退出软件"));
        lv_obj_set_width(u.dialog_btn[0], 260);
        u.dialog_n = 1;
    } else {
        set_text(u.dialog_title, rsl_ui_tr("需要完整内存模式"));
        lv_obj_set_style_text_color(u.dialog_title, lv_color_hex(RED), 0);
        snprintf(text, sizeof text,
                 rsl_ui_tr("检测到正以小程序模式启动（仅 %llu MiB 内存），本应用强制要求在完整内存模式下运行。\n\n"
                           "获取完整内存方式：\n"
                           "1. 点击“创建桌面快捷方式”，完成后退出并从 HOME 桌面启动 nx.renpy（风险提示：自制桌面快捷方式在部分系统或联网正版系统中可能存在 ban 机风险，请仅在离线或虚拟系统使用）；\n"
                           "2. 或拒绝退出，从 HOME 菜单按住 R 键启动任意游戏进入 Homebrew Menu 后再打开本应用。"),
                 (unsigned long long)(g.mem_total >> 20));
        lv_label_set_text(u.dialog_body, text);
        lv_obj_set_hidden(u.dialog_btn[SC_EXIT], false);
        set_text(u.dialog_btn[SC_EXIT], rsl_ui_tr("拒绝并退出"));
        lv_obj_set_width(u.dialog_btn[SC_EXIT], 220);
        set_text(u.dialog_btn[SC_ACCEPT], rsl_ui_tr("创建桌面快捷方式"));
        lv_obj_set_width(u.dialog_btn[SC_ACCEPT], 260);
        u.dialog_n = SC_COUNT;
    }
    u.dialog_focused = -1;
    u.dialog_kind_drawn = kind;
}

static void build_shortcut_dialog(lv_obj_t *s)
{
    lv_obj_t *c = dialog_card(s);
    u.dialog_title = label(c, f_l, RED, "");
    u.dialog_body = para(c, f_m, TEXT, "");
    lv_obj_t *row = flex(c, LV_FLEX_FLOW_ROW, 20);
    make_room(row);
    u.dialog_btn[SC_EXIT] = button(row, rsl_ui_tr("拒绝并退出"), 220);
    u.dialog_btn[SC_ACCEPT] = button(row, rsl_ui_tr("创建桌面快捷方式"), 260);
    hints(flex(c, LV_FLEX_FLOW_ROW, 28), HINTS(shortcut_hints));
    sync_library_dialog(g.dialog_open ? g.dialog_kind : DLG_APPLET_GATE);
}

void update_library(void)
{
    if (g.dialog_open && u.dialog_kind_drawn != g.dialog_kind)
        sync_library_dialog(g.dialog_kind);
}

void build_library(lv_obj_t *s)
{
    char buf[32];
    snprintf(buf, sizeof buf, rsl_ui_tr("%d 个游戏"), g.game_count);
    if (g.layout != LAYOUT_ROW || !g.game_count)
        label(u.head, f_m, DIM, buf);
    pill(u.chips, DIM, g.mode);
    if (!g.full_memory)
        pill(u.chips, AMBER, rsl_ui_tr("小程序模式：内存有限"));

    int y = HEADER_H;
    if (!g.sd_ok)
        y = banner(s, y, RED, rsl_ui_tr("SD 卡文件夹不可写：设置和日志将不会被保存。"));
    if (g.global_load == RSL_LOAD_BACKUP)
        y = banner(s, y, AMBER, rsl_ui_tr("手柄设置文件已损坏，已加载其备份副本。"));

    if (!g.game_count) {
        lv_obj_t *col = flex(s, LV_FLEX_FLOW_COLUMN, 12);
        lv_obj_set_flex_align(col, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        label(col, f_l, TEXT, rsl_ui_tr("还没有游戏"));
        lv_obj_t *t = label(col, f_m, DIM, rsl_ui_tr("从导入器发送游戏：按 + 并选择“通过 Wi-Fi 添加游戏”。\n"
                                           "或将游戏文件夹或 .zip 压缩包复制到 " GAMES_DIR "/"));
        lv_obj_set_style_text_align(t, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_text_line_space(t, 8, 0);
        lv_obj_align(col, LV_ALIGN_CENTER, 0, 0);
    } else if (g.layout == LAYOUT_ROW) {
        /* One line of covers along the bottom, the focused game named above them. */
        build_row(s, H - FOOTER_H - COVER_H - 2 * ROW_ROOM, &st_grow_row);
        lv_obj_set_pos(u.info, MARGIN, HEADER_H + 16);
        lv_obj_set_width(u.info, 760);
    } else {
        build_grid(s, y);
    }
    build_menu(s);
    build_shortcut_dialog(s);
}
