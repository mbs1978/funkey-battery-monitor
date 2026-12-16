#ifndef UI_CORE_H
#define UI_CORE_H

#include <stddef.h>
#include <stdint.h>

#define SCREEN_W 240
#define SCREEN_H 240
#define HISTORY_LEN 60

enum PowerStatus {
    STATUS_NO_SENSOR = 0,
    STATUS_CHARGING,
    STATUS_DISCHARGING,
    STATUS_NOT_CHARGING,
    STATUS_FULL,
    STATUS_UNKNOWN
};

typedef struct {
    int width;
    int height;
    int bpp;       /* 16 or 32 */
    int bpp_bytes; /* 2 or 4 */
    int stride;    /* bytes per row */
    int yoffset;
    int r_off;
    int g_off;
    int b_off;
} FBConfig;

typedef struct {
    int year;
    int month;
    int day;
    int hour;
    int minute;
    int second;
} CivilTime;

typedef struct {
    int found;
    char supply[32];
    int32_t volt_mv;     /* millivolts */
    int32_t cap_pct;     /* 0..100 */
    enum PowerStatus status;
    int32_t curr_ma;     /* signed milliamps (+ in, - out) */
    int32_t power_mw;    /* milliwatts */
    int usb_online;
    int has_temp;
    int32_t temp_tenths_c; /* tenths of degC, e.g. 342 => 34.2C */
} Telemetry;

typedef struct {
    FBConfig cfg;
    uint8_t bg_buf[SCREEN_W * SCREEN_H * 4];
    uint8_t fb_buf[SCREEN_W * SCREEN_H * 4];

    int page;
    uint32_t start_ms;
    uint32_t last_sample_ms;
    int has_last_sample;

    int32_t volt_hist[HISTORY_LEN];
    int32_t curr_hist[HISTORY_LEN];
    int hist_count;

    int has_minmax;
    int32_t min_volt_mv;
    int32_t max_volt_mv;

    int64_t session_uahs; /* micro-ampere-seconds (mA * ms) for exact integer mAh */
} BatteryApp;

void ui_init_app(BatteryApp *app, const FBConfig *cfg, uint32_t now_ms);
void ui_record_sample(BatteryApp *app, const Telemetry *t, uint32_t now_ms);
void ui_render_frame(BatteryApp *app, const Telemetry *t, uint32_t frame_idx,
                     const CivilTime *now_time, uint32_t now_ms);

void ui_epoch_to_civil(int64_t local_epoch_sec, CivilTime *out);
int32_t ui_parse_tz_offset(const char *tz_str);
int ui_parse_int64(const char *s, int64_t *out);
int ui_str_contains_ci(const char *haystack, const char *needle);
enum PowerStatus ui_parse_status(const char *s);
int32_t ui_fallback_capacity_from_mv(int32_t volt_mv);
uint32_t ui_pack_color(const FBConfig *cfg, uint8_t r, uint8_t g, uint8_t b);
int ui_text_width(const char *text, int scale);
const uint8_t *ui_find_glyph(char ch);

#endif
