#include "fried_esp_cyd_screen.h"

#include <esp_log.h>
#include <esp_err.h>

#include <lvgl.h>
#include <esp_lvgl_port.h>

#include "lcd.h"
#include "touch.h"

static const char* TAG = "fried_screen";

// internal handles (not exposed)
static esp_lcd_panel_io_handle_t s_lcd_io = NULL;
static esp_lcd_panel_handle_t    s_lcd_panel = NULL;
static esp_lcd_touch_handle_t    s_touch = NULL;
static lv_display_t*             s_lvgl_display = NULL;
static lv_obj_t* 				 s_screen = NULL;

// ---------------------------
// PUBLIC INIT
// ---------------------------
//#define FRIED_ESP_CYD_SCREEN_DEMO

#ifdef FRIED_ESP_CYD_SCREEN_DEMO
static void btn_color_event_cb(lv_event_t *e)
{
    lv_color_t *c = (lv_color_t *)lv_event_get_user_data(e);
    lv_obj_set_style_bg_color(s_screen, *c, LV_STATE_DEFAULT);
}


static void create_color_buttons()
{
    lv_coord_t w = lv_obj_get_width(s_screen);
    lv_coord_t h = lv_obj_get_height(s_screen);

    const lv_coord_t BTN_W = 60;
    const lv_coord_t BTN_H = 40;
    const lv_coord_t SPACING = 10;

    // ----------- Perimeter buttons -----------
    lv_color_t perimeter_colors[9] = {
        lv_color_make(255,0,0), lv_color_make(0,255,0), lv_color_make(0,0,255),
        lv_color_make(255,255,0), lv_color_make(0,255,255), lv_color_make(255,0,255),
        lv_color_make(128,128,128), lv_color_make(255,128,0), lv_color_make(0,128,255)
    };

	lv_point_t positions[8] = {
		{SPACING, SPACING},                       // top-left
		{w/2 - BTN_W/2, SPACING},                // top-center
		{w - BTN_W - SPACING, SPACING},          // top-right
		{SPACING, h/2 - BTN_H/2},                // middle-left
		{w - BTN_W - SPACING, h/2 - BTN_H/2},   // middle-right
		{SPACING, h - BTN_H - SPACING},          // bottom-left
		{w/2 - BTN_W/2, h - BTN_H - SPACING},   // bottom-center
		{w - BTN_W - SPACING, h - BTN_H - SPACING} // bottom-right
	};


	for(int i=0;i<8;i++) {
		lv_obj_t *btn = lv_btn_create(s_screen);
		lv_obj_set_size(btn, BTN_W, BTN_H);
		lv_obj_set_pos(btn, positions[i].x, positions[i].y);

		lv_color_t *c = (lv_color_t *)malloc(sizeof(lv_color_t));
		*c = perimeter_colors[i];
		lv_obj_add_event_cb(btn, btn_color_event_cb, LV_EVENT_CLICKED, c);
	}


    // ----------- Center 3x3 grid -----------
    lv_color_t grid_colors[9] = {
        lv_color_make(200,0,0), lv_color_make(0,200,0), lv_color_make(0,0,200),
        lv_color_make(200,200,0), lv_color_make(0,200,200), lv_color_make(200,0,200),
        lv_color_make(100,100,100), lv_color_make(200,100,0), lv_color_make(0,100,200)
    };

    lv_coord_t start_x = w/2 - 1.5*(BTN_W + SPACING);
    lv_coord_t start_y = h/2 - 1.5*(BTN_H + SPACING);

	int idx = 0;
	for(int row=0; row<3; row++) {
		for(int col=0; col<3; col++) {
			lv_obj_t *btn = lv_btn_create(s_screen);
			lv_obj_set_size(btn, BTN_W, BTN_H);
			lv_obj_set_pos(btn, start_x + col*(BTN_W+SPACING), start_y + row*(BTN_H+SPACING));

			lv_color_t *c = (lv_color_t *)malloc(sizeof(lv_color_t)); // use malloc
			*c = grid_colors[idx++];
			lv_obj_add_event_cb(btn, btn_color_event_cb, LV_EVENT_CLICKED, c);
		}
	}
}

#endif
void fs_set_brightness(uint8_t brightness)
{
	lcd_display_brightness_set(brightness);
}

void fs_init(void)
{
    ESP_LOGI(TAG, "Init LCD backlight");
    ESP_ERROR_CHECK(lcd_display_brightness_init());

    ESP_LOGI(TAG, "Init LCD panel");
    ESP_ERROR_CHECK(app_lcd_init(&s_lcd_io, &s_lcd_panel));

    ESP_LOGI(TAG, "Init LVGL");
    s_lvgl_display = app_lvgl_init(s_lcd_io, s_lcd_panel);
    if (!s_lvgl_display) {
        ESP_LOGE(TAG, "LVGL init failed");
        abort();
    }

    ESP_LOGI(TAG, "Init Touch");
    ESP_ERROR_CHECK(touch_init(&s_touch));

    lvgl_port_touch_cfg_t tc = {
        .disp   = s_lvgl_display,
        .handle = s_touch
    };
    lvgl_port_add_touch(&tc);

    // defaults
    lcd_display_brightness_set(75);
    lcd_display_rotate(s_lvgl_display, LV_DISPLAY_ROTATION_90);
	lvgl_port_lock(0);
	s_screen = lv_scr_act();
    lv_obj_set_style_bg_color(s_screen, lv_color_black(), LV_STATE_DEFAULT);
#ifdef FRIED_ESP_CYD_SCREEN_DEMO
    create_color_buttons();
#endif

    lvgl_port_unlock();

    ESP_LOGI(TAG, "fried_screen_init done :D");
}


// ---------------------------
// PUBLIC: create button
// ---------------------------
lv_obj_t* fs_new_button(int x, int y, int w, int h,
                                     const char* text, lv_event_cb_t cb)
{
    lvgl_port_lock(0);

    lv_obj_t* btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(btn, w, h);
    lv_obj_set_pos(btn, x, y);

    if (cb)
        lv_obj_add_event_cb(btn, cb, LV_EVENT_CLICKED, NULL);

    if (text) {
        lv_obj_t* lbl = lv_label_create(btn);
        lv_label_set_text(lbl, text);
        lv_obj_center(lbl);
    }

    lvgl_port_unlock();

    return btn;
}
