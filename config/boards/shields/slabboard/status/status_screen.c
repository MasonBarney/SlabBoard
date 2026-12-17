/*
 * SlabBoard nice!view status screen -- left half (BLE central).
 *
 * Based on ZMK's nice_view central widget (app/boards/shields/nice_view/
 * widgets/status.c, MIT, Copyright The ZMK Contributors), reworked so the
 * screen shows both halves:
 *
 *   L [battery]  host status    USB / BT connected / BT not connected / open
 *   R [battery]  split status   linked to the left half, or not
 *   1 2 3 4 5    BT profiles, small, on one line
 *   -----------
 *   WPM graph
 *   -----------
 *   Layer name
 *
 * The display is 160x68 and mounted sideways, so everything is drawn on
 * three 68x68 canvases in portrait and rotated, exactly as the stock widget
 * does it.
 *
 * The right half's battery comes from ZMK's split battery fetching
 * (CONFIG_ZMK_SPLIT_BLE_CENTRAL_BATTERY_LEVEL_FETCHING in slabboard_left.conf).
 * Its link state comes from Zephyr's own BLE connection callbacks: ZMK raises
 * no event on the central when the peripheral connects, but the split link is
 * the only connection this half makes in the BLE *central* role (to hosts it
 * is a peripheral), so the role tells the two apart -- the same test ZMK's
 * split/bluetooth/central.c uses.
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/kernel.h>
#include <zephyr/bluetooth/conn.h>
#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <lvgl.h>

#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/battery.h>
#include <zmk/usb.h>
#include <zmk/ble.h>
#include <zmk/endpoints.h>
#include <zmk/keymap.h>
#include <zmk/wpm.h>
#include <zmk/split/central.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/endpoint_changed.h>
#include <zmk/events/wpm_state_changed.h>
#include <zmk/events/layer_state_changed.h>

#define PROFILE_COUNT 5

#define CANVAS_SIZE 68
#define CANVAS_COLOR_FORMAT LV_COLOR_FORMAT_L8 /* smallest type sw_rotate supports */
#define CANVAS_BUF_SIZE                                                                            \
    LV_CANVAS_BUF_SIZE(CANVAS_SIZE, CANVAS_SIZE, LV_COLOR_FORMAT_GET_BPP(CANVAS_COLOR_FORMAT),     \
                       LV_DRAW_BUF_STRIDE_ALIGN)

#define BG lv_color_white()
#define FG lv_color_black()

LV_IMG_DECLARE(bolt);

struct slab_state {
    /* left (this half) */
    uint8_t battery;
    bool charging;
    struct zmk_endpoint_instance selected_endpoint;
    int active_profile_index;
    bool active_profile_connected;
    bool active_profile_bonded;
    bool profiles_connected[PROFILE_COUNT];
    bool profiles_bonded[PROFILE_COUNT];
    /* right (peripheral) */
    uint8_t right_battery;
    bool right_connected;
    /* misc */
    uint8_t layer_index;
    const char *layer_label;
    uint8_t wpm[10];
};

static struct {
    lv_obj_t *obj;
    uint8_t cbuf[CANVAS_BUF_SIZE];
    uint8_t cbuf2[CANVAS_BUF_SIZE];
    uint8_t cbuf3[CANVAS_BUF_SIZE];
    struct slab_state state;
} widget;

static bool widget_ready;

/* ---------------------------------------------------------------- drawing */

static void rotate_canvas(lv_obj_t *canvas) {
    uint8_t *buf = lv_canvas_get_draw_buf(canvas)->data;
    static uint8_t buf_copy[CANVAS_BUF_SIZE];
    memcpy(buf_copy, buf, sizeof(buf_copy));

    const uint32_t stride = lv_draw_buf_width_to_stride(CANVAS_SIZE, CANVAS_COLOR_FORMAT);
    lv_draw_sw_rotate(buf_copy, buf, CANVAS_SIZE, CANVAS_SIZE, stride, stride,
                      LV_DISPLAY_ROTATION_270, CANVAS_COLOR_FORMAT);
}

static void label_dsc(lv_draw_label_dsc_t *d, lv_color_t color, const lv_font_t *font,
                      lv_text_align_t align) {
    lv_draw_label_dsc_init(d);
    d->color = color;
    d->font = font;
    d->align = align;
}

static void draw_rect(lv_obj_t *canvas, int x, int y, int w, int h, lv_color_t color) {
    if (w <= 0 || h <= 0) {
        return;
    }
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.bg_color = color;

    lv_layer_t layer;
    lv_canvas_init_layer(canvas, &layer);
    lv_area_t coords = {x, y, x + w - 1, y + h - 1};
    lv_draw_rect(&layer, &d, &coords);
    lv_canvas_finish_layer(canvas, &layer);
}

static void draw_text(lv_obj_t *canvas, int x, int y, int max_w, lv_draw_label_dsc_t *d,
                      const char *txt) {
    lv_layer_t layer;
    lv_canvas_init_layer(canvas, &layer);
    d->text = txt;
    lv_area_t coords = {x, y, x + max_w, y + CANVAS_SIZE};
    lv_draw_label(&layer, d, &coords);
    lv_canvas_finish_layer(canvas, &layer);
}

static void draw_arc(lv_obj_t *canvas, int x, int y, int r, int32_t start, int32_t end,
                     uint8_t width) {
    lv_draw_arc_dsc_t d;
    lv_draw_arc_dsc_init(&d);
    d.color = FG;
    d.width = width;
    d.center.x = x;
    d.center.y = y;
    d.radius = r;
    d.start_angle = start;
    d.end_angle = end;

    lv_layer_t layer;
    lv_canvas_init_layer(canvas, &layer);
    lv_draw_arc(&layer, &d);
    lv_canvas_finish_layer(canvas, &layer);
}

static void draw_line(lv_obj_t *canvas, const lv_point_t points[], uint32_t n) {
    lv_draw_line_dsc_t d;
    lv_draw_line_dsc_init(&d);
    d.color = FG;
    d.width = 1;

    lv_layer_t layer;
    lv_canvas_init_layer(canvas, &layer);
    for (uint32_t i = 1; i < n; ++i) {
        d.p1.x = points[i - 1].x;
        d.p1.y = points[i - 1].y;
        d.p2.x = points[i].x;
        d.p2.y = points[i].y;
        lv_draw_line(&layer, &d);
    }
    lv_canvas_finish_layer(canvas, &layer);
}

/* Same 33x12 battery as the stock screen, at (x, y). */
static void draw_battery(lv_obj_t *canvas, int x, int y, uint8_t level, bool charging) {
    if (level > 100) {
        level = 100;
    }
    draw_rect(canvas, x, y, 29, 12, FG);
    draw_rect(canvas, x + 1, y + 1, 27, 10, BG);
    draw_rect(canvas, x + 2, y + 2, (level + 2) / 4, 8, FG);
    draw_rect(canvas, x + 30, y + 3, 3, 6, FG);
    draw_rect(canvas, x + 31, y + 4, 1, 4, BG);

    if (charging) {
        lv_draw_image_dsc_t img;
        lv_draw_image_dsc_init(&img);
        img.src = &bolt;

        lv_layer_t layer;
        lv_canvas_init_layer(canvas, &layer);
        lv_area_t coords = {x + 9, y - 3, x + 9 + bolt.header.w - 1, y - 3 + bolt.header.h - 1};
        lv_draw_image(&layer, &img, &coords);
        lv_canvas_finish_layer(canvas, &layer);
    }
}

/*
 * Top canvas: one row per half, then the BT profiles on one line.
 *
 *  y  0..15  L  [battery]  host symbol
 *  y 18..33  R  [battery]  split symbol
 *  y 40..54  (1)(2)(3)(4)(5)
 */
static void draw_top(void) {
    if (!widget_ready) {
        return;
    }
    const struct slab_state *s = &widget.state;
    lv_obj_t *canvas = lv_obj_get_child(widget.obj, 0);

    lv_draw_label_dsc_t side;
    label_dsc(&side, FG, &lv_font_montserrat_14, LV_TEXT_ALIGN_LEFT);
    lv_draw_label_dsc_t sym;
    label_dsc(&sym, FG, &lv_font_montserrat_16, LV_TEXT_ALIGN_RIGHT);
    lv_draw_label_dsc_t num;
    label_dsc(&num, FG, &lv_font_unscii_8, LV_TEXT_ALIGN_LEFT);
    lv_draw_label_dsc_t num_inv;
    label_dsc(&num_inv, BG, &lv_font_unscii_8, LV_TEXT_ALIGN_LEFT);

    lv_canvas_fill_bg(canvas, BG, LV_OPA_COVER);

    /* Left half: battery and host connection */
    draw_text(canvas, 0, 0, 12, &side, "L");
    draw_battery(canvas, 12, 2, s->battery, s->charging);

    char host[8] = {};
    switch (s->selected_endpoint.transport) {
    case ZMK_TRANSPORT_USB:
        strcat(host, LV_SYMBOL_USB);
        break;
    case ZMK_TRANSPORT_BLE:
        if (s->active_profile_bonded) {
            strcat(host, s->active_profile_connected ? LV_SYMBOL_WIFI : LV_SYMBOL_CLOSE);
        } else {
            strcat(host, LV_SYMBOL_SETTINGS);
        }
        break;
    default:
        break;
    }
    draw_text(canvas, 46, 0, 22, &sym, host);

    /* Right half: battery and split link */
    draw_text(canvas, 0, 18, 12, &side, "R");
    draw_battery(canvas, 12, 20, s->right_connected ? s->right_battery : 0, false);
    draw_text(canvas, 46, 18, 22, &sym, s->right_connected ? LV_SYMBOL_WIFI : LV_SYMBOL_CLOSE);

    /*
     * BT profiles: five 13 px circles in a row, 14 px apart, centred on the
     * canvas. Solid ring = connected, dashed ring = paired but not connected,
     * filled = the selected profile.
     */
    const int cy = 47;
    for (int i = 0; i < PROFILE_COUNT; i++) {
        const int cx = 6 + i * 14;
        const bool selected = i == s->active_profile_index;

        if (selected) {
            draw_arc(canvas, cx, cy, 6, 0, 360, 7);
        } else if (s->profiles_connected[i]) {
            draw_arc(canvas, cx, cy, 6, 0, 360, 1);
        } else if (s->profiles_bonded[i]) {
            for (int j = 0; j < 6; ++j) {
                draw_arc(canvas, cx, cy, 6, 60 * j + 10, 60 * (j + 1) - 10, 1);
            }
        }

        char label[2];
        snprintf(label, sizeof(label), "%d", i + 1);
        draw_text(canvas, cx - 3, cy - 4, 8, selected ? &num_inv : &num, label);
    }

    rotate_canvas(canvas);
}

/* Middle canvas: the stock WPM graph, unchanged apart from its position. */
static void draw_middle(void) {
    if (!widget_ready) {
        return;
    }
    const struct slab_state *s = &widget.state;
    lv_obj_t *canvas = lv_obj_get_child(widget.obj, 1);

    lv_draw_label_dsc_t wpm_dsc;
    label_dsc(&wpm_dsc, FG, &lv_font_unscii_8, LV_TEXT_ALIGN_RIGHT);

    lv_canvas_fill_bg(canvas, BG, LV_OPA_COVER);

    draw_rect(canvas, 0, 6, 68, 42, FG);
    draw_rect(canvas, 1, 7, 66, 40, BG);

    char wpm_text[6] = {};
    snprintf(wpm_text, sizeof(wpm_text), "%d", s->wpm[9]);
    draw_text(canvas, 42, 37, 24, &wpm_dsc, wpm_text);

    int max = 0, min = 256;
    for (int i = 0; i < 10; i++) {
        max = MAX(max, s->wpm[i]);
        min = MIN(min, s->wpm[i]);
    }
    int range = max - min;
    if (range == 0) {
        range = 1;
    }

    lv_point_t points[10];
    for (int i = 0; i < 10; i++) {
        points[i].x = 2 + i * 7;
        points[i].y = 45 - (s->wpm[i] - min) * 36 / range;
    }
    draw_line(canvas, points, 10);

    rotate_canvas(canvas);
}

/* Bottom canvas (only its first ~24 rows are on screen): the layer name. */
static void draw_bottom(void) {
    if (!widget_ready) {
        return;
    }
    const struct slab_state *s = &widget.state;
    lv_obj_t *canvas = lv_obj_get_child(widget.obj, 2);

    lv_draw_label_dsc_t d;
    label_dsc(&d, FG, &lv_font_montserrat_14, LV_TEXT_ALIGN_CENTER);

    lv_canvas_fill_bg(canvas, BG, LV_OPA_COVER);

    if (s->layer_label == NULL || strlen(s->layer_label) == 0) {
        char text[10] = {};
        snprintf(text, sizeof(text), "LAYER %i", s->layer_index);
        draw_text(canvas, 0, 5, 68, &d, text);
    } else {
        draw_text(canvas, 0, 5, 68, &d, s->layer_label);
    }

    rotate_canvas(canvas);
}

/* ------------------------------------------------- left battery and USB */

struct battery_status_state {
    uint8_t level;
    bool usb_present;
};

static void battery_status_update_cb(struct battery_status_state st) {
    widget.state.battery = st.level;
    widget.state.charging = st.usb_present;
    draw_top();
}

static struct battery_status_state battery_status_get_state(const zmk_event_t *eh) {
    const struct zmk_battery_state_changed *ev = as_zmk_battery_state_changed(eh);
    return (struct battery_status_state){
        .level = (ev != NULL) ? ev->state_of_charge : zmk_battery_state_of_charge(),
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
        .usb_present = zmk_usb_is_powered(),
#endif
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_battery_status, struct battery_status_state,
                            battery_status_update_cb, battery_status_get_state)
ZMK_SUBSCRIPTION(widget_battery_status, zmk_battery_state_changed);
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(widget_battery_status, zmk_usb_conn_state_changed);
#endif

/* ------------------------------------------------------ right battery */

struct right_battery_state {
    uint8_t level;
};

static void right_battery_update_cb(struct right_battery_state st) {
    widget.state.right_battery = st.level;
    draw_top();
}

static struct right_battery_state right_battery_get_state(const zmk_event_t *eh) {
    const struct zmk_peripheral_battery_state_changed *ev =
        as_zmk_peripheral_battery_state_changed(eh);
    uint8_t level = 0;
    if (ev != NULL) {
        level = ev->state_of_charge;
    } else {
        zmk_split_central_get_peripheral_battery_level(0, &level);
    }
    return (struct right_battery_state){.level = level};
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_right_battery, struct right_battery_state,
                            right_battery_update_cb, right_battery_get_state)
ZMK_SUBSCRIPTION(widget_right_battery, zmk_peripheral_battery_state_changed);

/* ------------------------------------------------------- right link */

static atomic_t right_connected;

static void right_link_work_cb(struct k_work *work) {
    widget.state.right_connected = atomic_get(&right_connected);
    draw_top();
}
K_WORK_DEFINE(right_link_work, right_link_work_cb);

static bool is_split_link(struct bt_conn *conn) {
    struct bt_conn_info info;
    return bt_conn_get_info(conn, &info) == 0 && info.role == BT_CONN_ROLE_CENTRAL;
}

static void count_split_links(struct bt_conn *conn, void *data) {
    struct bt_conn_info info;
    if (bt_conn_get_info(conn, &info) == 0 && info.role == BT_CONN_ROLE_CENTRAL &&
        info.state == BT_CONN_STATE_CONNECTED) {
        (*(int *)data)++;
    }
}

static void right_link_refresh(void) {
    int links = 0;
    bt_conn_foreach(BT_CONN_TYPE_LE, count_split_links, &links);
    atomic_set(&right_connected, links > 0);
    if (zmk_display_is_initialized()) {
        k_work_submit_to_queue(zmk_display_work_q(), &right_link_work);
    }
}

static void on_connected(struct bt_conn *conn, uint8_t err) {
    if (err == 0 && is_split_link(conn)) {
        atomic_set(&right_connected, true);
        if (zmk_display_is_initialized()) {
            k_work_submit_to_queue(zmk_display_work_q(), &right_link_work);
        }
    }
}

static void on_disconnected(struct bt_conn *conn, uint8_t reason) {
    if (is_split_link(conn)) {
        atomic_set(&right_connected, false);
        if (zmk_display_is_initialized()) {
            k_work_submit_to_queue(zmk_display_work_q(), &right_link_work);
        }
    }
}

BT_CONN_CB_DEFINE(slab_status_conn_cb) = {
    .connected = on_connected,
    .disconnected = on_disconnected,
};

/* ------------------------------------------------ host / BT profiles */

struct output_status_state {
    struct zmk_endpoint_instance selected_endpoint;
    int active_profile_index;
    bool active_profile_connected;
    bool active_profile_bonded;
    bool profiles_connected[PROFILE_COUNT];
    bool profiles_bonded[PROFILE_COUNT];
};

static void output_status_update_cb(struct output_status_state st) {
    struct slab_state *s = &widget.state;
    s->selected_endpoint = st.selected_endpoint;
    s->active_profile_index = st.active_profile_index;
    s->active_profile_connected = st.active_profile_connected;
    s->active_profile_bonded = st.active_profile_bonded;
    for (int i = 0; i < PROFILE_COUNT; ++i) {
        s->profiles_connected[i] = st.profiles_connected[i];
        s->profiles_bonded[i] = st.profiles_bonded[i];
    }
    draw_top();
}

static struct output_status_state output_status_get_state(const zmk_event_t *_eh) {
    struct output_status_state st = {
        .selected_endpoint = zmk_endpoint_get_selected(),
        .active_profile_index = zmk_ble_active_profile_index(),
        .active_profile_connected = zmk_ble_active_profile_is_connected(),
        .active_profile_bonded = !zmk_ble_active_profile_is_open(),
    };
    for (int i = 0; i < MIN(PROFILE_COUNT, ZMK_BLE_PROFILE_COUNT); ++i) {
        st.profiles_connected[i] = zmk_ble_profile_is_connected(i);
        st.profiles_bonded[i] = !zmk_ble_profile_is_open(i);
    }
    return st;
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_output_status, struct output_status_state,
                            output_status_update_cb, output_status_get_state)
ZMK_SUBSCRIPTION(widget_output_status, zmk_endpoint_changed);
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(widget_output_status, zmk_usb_conn_state_changed);
#endif
ZMK_SUBSCRIPTION(widget_output_status, zmk_ble_active_profile_changed);

/* -------------------------------------------------------------- layer */

struct layer_status_state {
    zmk_keymap_layer_index_t index;
    const char *label;
};

static void layer_status_update_cb(struct layer_status_state st) {
    widget.state.layer_index = st.index;
    widget.state.layer_label = st.label;
    draw_bottom();
}

static struct layer_status_state layer_status_get_state(const zmk_event_t *eh) {
    zmk_keymap_layer_index_t index = zmk_keymap_highest_layer_active();
    return (struct layer_status_state){
        .index = index, .label = zmk_keymap_layer_name(zmk_keymap_layer_index_to_id(index))};
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_layer_status, struct layer_status_state, layer_status_update_cb,
                            layer_status_get_state)
ZMK_SUBSCRIPTION(widget_layer_status, zmk_layer_state_changed);

/* ---------------------------------------------------------------- WPM */

struct wpm_status_state {
    uint8_t wpm;
};

static void wpm_status_update_cb(struct wpm_status_state st) {
    for (int i = 0; i < 9; i++) {
        widget.state.wpm[i] = widget.state.wpm[i + 1];
    }
    widget.state.wpm[9] = st.wpm;
    draw_middle();
}

static struct wpm_status_state wpm_status_get_state(const zmk_event_t *eh) {
    return (struct wpm_status_state){.wpm = zmk_wpm_get_state()};
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_wpm_status, struct wpm_status_state, wpm_status_update_cb,
                            wpm_status_get_state)
ZMK_SUBSCRIPTION(widget_wpm_status, zmk_wpm_state_changed);

/* ------------------------------------------------------------- screen */

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);

    widget.obj = lv_obj_create(screen);
    lv_obj_set_size(widget.obj, 160, 68);
    lv_obj_align(widget.obj, LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *top = lv_canvas_create(widget.obj);
    lv_obj_align(top, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_canvas_set_buffer(top, widget.cbuf, CANVAS_SIZE, CANVAS_SIZE, CANVAS_COLOR_FORMAT);

    lv_obj_t *middle = lv_canvas_create(widget.obj);
    lv_obj_align(middle, LV_ALIGN_TOP_LEFT, 24, 0);
    lv_canvas_set_buffer(middle, widget.cbuf2, CANVAS_SIZE, CANVAS_SIZE, CANVAS_COLOR_FORMAT);

    lv_obj_t *bottom = lv_canvas_create(widget.obj);
    lv_obj_align(bottom, LV_ALIGN_TOP_LEFT, -44, 0);
    lv_canvas_set_buffer(bottom, widget.cbuf3, CANVAS_SIZE, CANVAS_SIZE, CANVAS_COLOR_FORMAT);

    widget_ready = true;

    widget_battery_status_init();
    widget_right_battery_init();
    widget_output_status_init();
    widget_layer_status_init();
    widget_wpm_status_init();
    right_link_refresh();
    right_link_work_cb(NULL);

    return screen;
}
