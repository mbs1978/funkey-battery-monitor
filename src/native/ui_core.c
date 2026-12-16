#include "ui_core.h"

typedef struct {
    char ch;
    uint8_t rows[7];
} Glyph;

static const Glyph FONT_TABLE[] = {
    {'0', {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}},
    {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}},
    {'3', {0x1F, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0E}},
    {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}},
    {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
    {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}},
    {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
    {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}},
    {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}},
    {':', {0x00, 0x0C, 0x0C, 0x00, 0x0C, 0x0C, 0x00}},
    {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C}},
    {',', {0x00, 0x00, 0x00, 0x00, 0x0C, 0x04, 0x08}},
    {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
    {'+', {0x00, 0x04, 0x04, 0x1F, 0x04, 0x04, 0x00}},
    {'%', {0x19, 0x19, 0x02, 0x04, 0x08, 0x13, 0x13}},
    {'/', {0x01, 0x01, 0x02, 0x04, 0x08, 0x10, 0x10}},
    {'<', {0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02}},
    {'>', {0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08}},
    {'(', {0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02}},
    {')', {0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08}},
    {'[', {0x0E, 0x08, 0x08, 0x08, 0x08, 0x08, 0x0E}},
    {']', {0x0E, 0x02, 0x02, 0x02, 0x02, 0x02, 0x0E}},
    {'=', {0x00, 0x00, 0x1F, 0x00, 0x1F, 0x00, 0x00}},
    {'!', {0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04}},
    {'?', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04}},
    {'_', {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F}},
    {'*', {0x06, 0x09, 0x06, 0x00, 0x00, 0x00, 0x00}}, /* degree glyph mapped for '*' and UTF-8 deg */
    {' ', {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}},
    {'A', {0x0E, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'B', {0x1E, 0x11, 0x11, 0x1E, 0x11, 0x11, 0x1E}},
    {'C', {0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}},
    {'D', {0x1C, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1C}},
    {'E', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}},
    {'F', {0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x10}},
    {'G', {0x0E, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0F}},
    {'H', {0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}},
    {'I', {0x0E, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}},
    {'J', {0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0C}},
    {'K', {0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11}},
    {'L', {0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F}},
    {'M', {0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}},
    {'N', {0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11}},
    {'O', {0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'P', {0x1E, 0x11, 0x11, 0x1E, 0x10, 0x10, 0x10}},
    {'Q', {0x0E, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0D}},
    {'R', {0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}},
    {'S', {0x0F, 0x10, 0x10, 0x0E, 0x01, 0x01, 0x1E}},
    {'T', {0x1F, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04}},
    {'U', {0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}},
    {'V', {0x11, 0x11, 0x11, 0x11, 0x11, 0x0A, 0x04}},
    {'W', {0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11}},
    {'X', {0x11, 0x11, 0x0A, 0x04, 0x0A, 0x11, 0x11}},
    {'Y', {0x11, 0x11, 0x11, 0x0A, 0x04, 0x04, 0x04}},
    {'Z', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1F}},
    {'h', {0x10, 0x10, 0x16, 0x19, 0x11, 0x11, 0x11}},
    {'m', {0x00, 0x00, 0x1A, 0x15, 0x15, 0x11, 0x11}},
};

static const uint8_t BLANK_GLYPH[7] = {0, 0, 0, 0, 0, 0, 0};

static int str_len(const char *s) {
    int n = 0;
    while (s && s[n]) n++;
    return n;
}

static char to_upper(char ch) {
    if (ch >= 'a' && ch <= 'z') return (char)(ch - 'a' + 'A');
    return ch;
}

int ui_str_contains_ci(const char *haystack, const char *needle) {
    int i, j;
    if (!haystack || !needle || !needle[0]) return 0;
    for (i = 0; haystack[i]; i++) {
        for (j = 0; needle[j]; j++) {
            if (!haystack[i + j]) break;
            if (to_upper(haystack[i + j]) != to_upper(needle[j])) break;
        }
        if (!needle[j]) return 1;
    }
    return 0;
}

static void mem_copy(void *dst, const void *src, size_t n) {
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    size_t i;
    for (i = 0; i < n; i++) d[i] = s[i];
}

const uint8_t *ui_find_glyph(char ch) {
    size_t i;
    size_t count = sizeof(FONT_TABLE) / sizeof(FONT_TABLE[0]);
    for (i = 0; i < count; i++) {
        if (FONT_TABLE[i].ch == ch) return FONT_TABLE[i].rows;
    }
    if (ch >= 'a' && ch <= 'z') {
        char up = to_upper(ch);
        for (i = 0; i < count; i++) {
            if (FONT_TABLE[i].ch == up) return FONT_TABLE[i].rows;
        }
    }
    return BLANK_GLYPH;
}

int ui_text_width(const char *text, int scale) {
    int len = str_len(text);
    if (len <= 0) return 0;
    return len * 6 * scale - scale;
}

uint32_t ui_pack_color(const FBConfig *cfg, uint8_t r, uint8_t g, uint8_t b) {
    if (cfg->bpp == 16) {
        return (uint32_t)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3));
    }
    if (cfg->r_off == 0 && cfg->b_off == 16) {
        return ((uint32_t)255 << 24) | ((uint32_t)b << 16) | ((uint32_t)g << 8) | (uint32_t)r;
    }
    return ((uint32_t)255 << 24) | ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
}

static void put_pixel(BatteryApp *app, int x, int y, uint32_t col) {
    uint8_t *p;
    if (x < 0 || x >= SCREEN_W || y < 0 || y >= SCREEN_H) return;
    p = app->fb_buf + (size_t)y * (size_t)(SCREEN_W * app->cfg.bpp_bytes) +
        (size_t)x * (size_t)app->cfg.bpp_bytes;
    if (app->cfg.bpp == 16) {
        p[0] = (uint8_t)(col & 0xFF);
        p[1] = (uint8_t)((col >> 8) & 0xFF);
    } else {
        p[0] = (uint8_t)(col & 0xFF);
        p[1] = (uint8_t)((col >> 8) & 0xFF);
        p[2] = (uint8_t)((col >> 16) & 0xFF);
        p[3] = (uint8_t)((col >> 24) & 0xFF);
    }
}

static void fill_rect(BatteryApp *app, int x, int y, int w, int h, uint32_t col) {
    int x0 = x < 0 ? 0 : x;
    int y0 = y < 0 ? 0 : y;
    int x1 = (x + w) > SCREEN_W ? SCREEN_W : (x + w);
    int y1 = (y + h) > SCREEN_H ? SCREEN_H : (y + h);
    int py, px;
    if (x1 <= x0 || y1 <= y0) return;

    if (app->cfg.bpp == 16) {
        uint8_t lo = (uint8_t)(col & 0xFF);
        uint8_t hi = (uint8_t)((col >> 8) & 0xFF);
        for (py = y0; py < y1; py++) {
            uint8_t *row = app->fb_buf + (size_t)py * (SCREEN_W * 2) + (size_t)x0 * 2;
            for (px = 0; px < (x1 - x0); px++) {
                row[px * 2] = lo;
                row[px * 2 + 1] = hi;
            }
        }
    } else {
        uint8_t c0 = (uint8_t)(col & 0xFF);
        uint8_t c1 = (uint8_t)((col >> 8) & 0xFF);
        uint8_t c2 = (uint8_t)((col >> 16) & 0xFF);
        uint8_t c3 = (uint8_t)((col >> 24) & 0xFF);
        for (py = y0; py < y1; py++) {
            uint8_t *row = app->fb_buf + (size_t)py * (SCREEN_W * 4) + (size_t)x0 * 4;
            for (px = 0; px < (x1 - x0); px++) {
                row[px * 4] = c0;
                row[px * 4 + 1] = c1;
                row[px * 4 + 2] = c2;
                row[px * 4 + 3] = c3;
            }
        }
    }
}

static void draw_rounded_card(BatteryApp *app, int x, int y, int w, int h,
                              uint32_t fill_col, uint32_t border_col, int has_border) {
    if (has_border) {
        fill_rect(app, x + 2, y, w - 4, h, border_col);
        fill_rect(app, x, y + 2, w, h - 4, border_col);
        fill_rect(app, x + 1, y + 1, w - 2, h - 2, border_col);
        fill_rect(app, x + 2, y + 1, w - 4, h - 2, fill_col);
        fill_rect(app, x + 1, y + 2, w - 2, h - 4, fill_col);
    } else {
        fill_rect(app, x + 2, y, w - 4, h, fill_col);
        fill_rect(app, x, y + 2, w, h - 4, fill_col);
        fill_rect(app, x + 1, y + 1, w - 2, h - 2, fill_col);
    }
}

static void draw_line(BatteryApp *app, int x0, int y0, int x1, int y1, uint32_t col) {
    int dx = x1 > x0 ? (x1 - x0) : (x0 - x1);
    int dy = -(y1 > y0 ? (y1 - y0) : (y0 - y1));
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        put_pixel(app, x0, y0, col);
        if (x0 == x1 && y0 == y1) break;
        {
            int e2 = 2 * err;
            if (e2 >= dy) {
                err += dy;
                x0 += sx;
            }
            if (e2 <= dx) {
                err += dx;
                y0 += sy;
            }
        }
    }
}

static void draw_text(BatteryApp *app, int x, int y, const char *text, int scale,
                      uint32_t col, uint32_t shadow_col, int has_shadow) {
    int cx = x;
    int i, r_idx, c_idx;
    if (!text) return;
    for (i = 0; text[i]; i++) {
        const uint8_t *glyph = ui_find_glyph(text[i]);
        for (r_idx = 0; r_idx < 7; r_idx++) {
            uint8_t row = glyph[r_idx];
            for (c_idx = 0; c_idx < 5; c_idx++) {
                if (row & (1 << (4 - c_idx))) {
                    int px = cx + c_idx * scale;
                    int py = y + r_idx * scale;
                    if (has_shadow) {
                        fill_rect(app, px + 1, py + 1, scale, scale, shadow_col);
                    }
                    fill_rect(app, px, py, scale, scale, col);
                }
            }
        }
        cx += 6 * scale;
    }
}

static int append_str(char *dst, int pos, int cap, const char *src) {
    int i = 0;
    while (src && src[i] && pos < cap - 1) {
        dst[pos++] = src[i++];
    }
    dst[pos] = '\0';
    return pos;
}

static int append_uint_pad(char *dst, int pos, int cap, uint32_t val, int min_width, char pad) {
    char tmp[16];
    int n = 0;
    int i;
    if (val == 0) {
        tmp[n++] = '0';
    } else {
        while (val > 0 && n < 15) {
            tmp[n++] = (char)('0' + (val % 10));
            val /= 10;
        }
    }
    while (n < min_width && n < 15) {
        tmp[n++] = pad;
    }
    for (i = n - 1; i >= 0 && pos < cap - 1; i--) {
        dst[pos++] = tmp[i];
    }
    dst[pos] = '\0';
    return pos;
}

static int append_sint(char *dst, int pos, int cap, int32_t val, int force_plus) {
    uint32_t mag;
    if (val < 0) {
        if (pos < cap - 1) dst[pos++] = '-';
        mag = (uint32_t)(-val);
    } else {
        if (force_plus && val > 0 && pos < cap - 1) dst[pos++] = '+';
        mag = (uint32_t)val;
    }
    return append_uint_pad(dst, pos, cap, mag, 1, '0');
}

static int append_fixed3(char *dst, int pos, int cap, int32_t milli_val) {
    uint32_t mag;
    if (milli_val < 0) {
        if (pos < cap - 1) dst[pos++] = '-';
        mag = (uint32_t)(-milli_val);
    } else {
        mag = (uint32_t)milli_val;
    }
    pos = append_uint_pad(dst, pos, cap, mag / 1000, 1, '0');
    if (pos < cap - 1) dst[pos++] = '.';
    return append_uint_pad(dst, pos, cap, mag % 1000, 3, '0');
}

static int append_fixed2(char *dst, int pos, int cap, int32_t centi_val, int force_plus) {
    uint32_t mag;
    if (centi_val < 0) {
        if (pos < cap - 1) dst[pos++] = '-';
        mag = (uint32_t)(-centi_val);
    } else {
        if (force_plus && pos < cap - 1) dst[pos++] = '+';
        mag = (uint32_t)centi_val;
    }
    pos = append_uint_pad(dst, pos, cap, mag / 100, 1, '0');
    if (pos < cap - 1) dst[pos++] = '.';
    return append_uint_pad(dst, pos, cap, mag % 100, 2, '0');
}

int ui_parse_int64(const char *s, int64_t *out) {
    int i = 0;
    int neg = 0;
    int64_t val = 0;
    int digits = 0;
    if (!s || !out) return 0;
    while (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' || s[i] == '\r') i++;
    if (s[i] == '-') {
        neg = 1;
        i++;
    } else if (s[i] == '+') {
        i++;
    }
    while (s[i] >= '0' && s[i] <= '9') {
        val = val * 10 + (s[i] - '0');
        digits++;
        i++;
    }
    if (!digits) return 0;
    *out = neg ? -val : val;
    return 1;
}

int32_t ui_parse_tz_offset(const char *tz_str) {
    int sign = 1;
    int i = 0;
    int hh, mm;
    if (!tz_str) return 0;
    while (tz_str[i] == ' ' || tz_str[i] == '\t') i++;
    if (tz_str[i] == '-') {
        sign = -1;
        i++;
    } else if (tz_str[i] == '+') {
        i++;
    } else {
        return 0;
    }
    if (tz_str[i] < '0' || tz_str[i] > '9' ||
        tz_str[i + 1] < '0' || tz_str[i + 1] > '9' ||
        tz_str[i + 2] < '0' || tz_str[i + 2] > '9' ||
        tz_str[i + 3] < '0' || tz_str[i + 3] > '9') {
        return 0;
    }
    hh = (tz_str[i] - '0') * 10 + (tz_str[i + 1] - '0');
    mm = (tz_str[i + 2] - '0') * 10 + (tz_str[i + 3] - '0');
    return sign * (hh * 3600 + mm * 60);
}

void ui_epoch_to_civil(int64_t local_epoch_sec, CivilTime *out) {
    int64_t days;
    int64_t rem;
    int64_t z, era, doe, yoe, y, doy, mp;
    if (!out) return;

    days = local_epoch_sec / 86400;
    rem = local_epoch_sec % 86400;
    if (rem < 0) {
        rem += 86400;
        days -= 1;
    }

    out->hour = (int)(rem / 3600);
    out->minute = (int)((rem % 3600) / 60);
    out->second = (int)(rem % 60);

    /* Howard Hinnant civil-from-days */
    z = days + 719468;
    era = (z >= 0 ? z : z - 146096) / 146097;
    doe = z - era * 146097;
    yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    y = yoe + era * 400;
    doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    mp = (5 * doy + 2) / 153;
    out->day = (int)(doy - (153 * mp + 2) / 5 + 1);
    out->month = (int)(mp < 10 ? mp + 3 : mp - 9);
    out->year = (int)(y + (out->month <= 2 ? 1 : 0));
}

enum PowerStatus ui_parse_status(const char *s) {
    if (!s || !s[0]) return STATUS_UNKNOWN;
    if (ui_str_contains_ci(s, "DISCHARG")) return STATUS_DISCHARGING;
    if (ui_str_contains_ci(s, "NOT") && ui_str_contains_ci(s, "CHARG")) return STATUS_NOT_CHARGING;
    if (ui_str_contains_ci(s, "CHARG")) return STATUS_CHARGING;
    if (ui_str_contains_ci(s, "FULL")) return STATUS_FULL;
    return STATUS_UNKNOWN;
}

int32_t ui_fallback_capacity_from_mv(int32_t volt_mv) {
    int32_t pct;
    if (volt_mv <= 3300) return 0;
    if (volt_mv >= 4150) return 100;
    pct = (volt_mv - 3300) * 100 / (4150 - 3300);
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    return pct;
}

void ui_init_app(BatteryApp *app, const FBConfig *cfg, uint32_t now_ms) {
    int x, y;
    app->cfg = *cfg;
    app->page = 0;
    app->start_ms = now_ms;
    app->last_sample_ms = 0;
    app->has_last_sample = 0;
    app->hist_count = 0;
    app->has_minmax = 0;
    app->min_volt_mv = 0;
    app->max_volt_mv = 0;
    app->session_uahs = 0;

    for (y = 0; y < SCREEN_H; y++) {
        int r = 20 + (y * 22) / (SCREEN_H - 1);
        int g = 38 + (y * 30) / (SCREEN_H - 1);
        int b = 58 + (y * 40) / (SCREEN_H - 1);
        uint32_t col = ui_pack_color(&app->cfg, (uint8_t)r, (uint8_t)g, (uint8_t)b);
        if (app->cfg.bpp == 16) {
            uint8_t lo = (uint8_t)(col & 0xFF);
            uint8_t hi = (uint8_t)((col >> 8) & 0xFF);
            uint8_t *row = app->bg_buf + (size_t)y * (SCREEN_W * 2);
            for (x = 0; x < SCREEN_W; x++) {
                row[x * 2] = lo;
                row[x * 2 + 1] = hi;
            }
        } else {
            uint8_t c0 = (uint8_t)(col & 0xFF);
            uint8_t c1 = (uint8_t)((col >> 8) & 0xFF);
            uint8_t c2 = (uint8_t)((col >> 16) & 0xFF);
            uint8_t c3 = (uint8_t)((col >> 24) & 0xFF);
            uint8_t *row = app->bg_buf + (size_t)y * (SCREEN_W * 4);
            for (x = 0; x < SCREEN_W; x++) {
                row[x * 4] = c0;
                row[x * 4 + 1] = c1;
                row[x * 4 + 2] = c2;
                row[x * 4 + 3] = c3;
            }
        }
    }
    mem_copy(app->fb_buf, app->bg_buf, (size_t)(SCREEN_W * SCREEN_H * app->cfg.bpp_bytes));
}

void ui_record_sample(BatteryApp *app, const Telemetry *t, uint32_t now_ms) {
    int i;
    if (!t->found) return;

    if (app->hist_count < HISTORY_LEN) {
        app->volt_hist[app->hist_count] = t->volt_mv;
        app->curr_hist[app->hist_count] = t->curr_ma;
        app->hist_count++;
    } else {
        for (i = 0; i < HISTORY_LEN - 1; i++) {
            app->volt_hist[i] = app->volt_hist[i + 1];
            app->curr_hist[i] = app->curr_hist[i + 1];
        }
        app->volt_hist[HISTORY_LEN - 1] = t->volt_mv;
        app->curr_hist[HISTORY_LEN - 1] = t->curr_ma;
    }

    if (!app->has_minmax) {
        app->has_minmax = 1;
        app->min_volt_mv = t->volt_mv;
        app->max_volt_mv = t->volt_mv;
    } else {
        if (t->volt_mv < app->min_volt_mv) app->min_volt_mv = t->volt_mv;
        if (t->volt_mv > app->max_volt_mv) app->max_volt_mv = t->volt_mv;
    }

    if (app->has_last_sample) {
        uint32_t dt_ms = now_ms - app->last_sample_ms;
        app->session_uahs += (int64_t)t->curr_ma * (int64_t)dt_ms;
    }
    app->last_sample_ms = now_ms;
    app->has_last_sample = 1;
}

static const char *status_label(enum PowerStatus st) {
    switch (st) {
        case STATUS_CHARGING:     return "CHARGING";
        case STATUS_DISCHARGING:  return "DISCHARGE";
        case STATUS_NOT_CHARGING: return "NOT CHRG";
        case STATUS_FULL:         return "FULL";
        case STATUS_NO_SENSOR:    return "NO SENSOR";
        default:                  return "UNKNOWN";
    }
}

static void draw_kv_row(BatteryApp *app, int y, const char *key, const char *val,
                        uint32_t key_col, uint32_t val_col) {
    int vw = ui_text_width(val, 2);
    int vx = 220 - vw;
    if (vx < 92) vx = 92;
    draw_text(app, 20, y, key, 2, key_col, 0, 0);
    draw_text(app, vx, y, val, 2, val_col, 0, 0);
}

static void draw_sparkline(BatteryApp *app, int x, int y, int w, int h,
                           const int32_t *values, int count,
                           uint32_t line_col, uint32_t bg_col,
                           uint32_t grid_col, uint32_t zero_col,
                           int32_t min_span, int zero_line) {
    int i;
    int32_t lo, hi, span;
    int px[HISTORY_LEN], py[HISTORY_LEN];

    fill_rect(app, x, y, w, h, bg_col);
    fill_rect(app, x, y + h / 2, w, 1, grid_col);
    if (count <= 0) return;

    lo = values[0];
    hi = values[0];
    for (i = 1; i < count; i++) {
        if (values[i] < lo) lo = values[i];
        if (values[i] > hi) hi = values[i];
    }
    if (zero_line) {
        if (lo > 0) lo = 0;
        if (hi < 0) hi = 0;
    }
    if (hi - lo < min_span) {
        int32_t mid = (hi + lo) / 2;
        lo = mid - min_span / 2;
        hi = mid + min_span / 2;
    }
    span = hi - lo;
    if (span <= 0) span = 1;

    if (zero_line && lo <= 0 && 0 <= hi) {
        int32_t zy = y + h - 3 - (int32_t)(((int64_t)(0 - lo) * (h - 6)) / span);
        fill_rect(app, x, (int)zy, w, 1, zero_col);
    }

    if (count == 1) {
        int32_t sy = y + h - 3 - (int32_t)(((int64_t)(values[0] - lo) * (h - 6)) / span);
        fill_rect(app, x + w - 4, (int)sy - 1, 3, 3, line_col);
        return;
    }

    {
        int start_idx = HISTORY_LEN - count;
        for (i = 0; i < count; i++) {
            px[i] = x + 2 + ((start_idx + i) * (w - 4)) / (HISTORY_LEN - 1);
            py[i] = y + h - 3 - (int)((((int64_t)(values[i] - lo)) * (h - 6)) / span);
        }
        for (i = 0; i < count - 1; i++) {
            draw_line(app, px[i], py[i], px[i + 1], py[i + 1], line_col);
            draw_line(app, px[i], py[i] + 1, px[i + 1], py[i + 1] + 1, line_col);
        }
    }
}

static void render_dashboard(BatteryApp *app, const Telemetry *t, uint32_t frame_idx,
                             const CivilTime *now_time) {
    uint32_t c_card = ui_pack_color(&app->cfg, 17, 29, 43);
    uint32_t c_card_alt = ui_pack_color(&app->cfg, 23, 38, 56);
    uint32_t c_border = ui_pack_color(&app->cfg, 70, 108, 138);
    uint32_t c_batt_border = ui_pack_color(&app->cfg, 180, 210, 232);
    uint32_t c_batt_bg = ui_pack_color(&app->cfg, 12, 22, 32);
    uint32_t c_white = ui_pack_color(&app->cfg, 244, 248, 252);
    uint32_t c_shadow = ui_pack_color(&app->cfg, 10, 16, 24);
    uint32_t c_muted = ui_pack_color(&app->cfg, 152, 184, 208);
    uint32_t c_gold = ui_pack_color(&app->cfg, 255, 214, 102);
    uint32_t c_green = ui_pack_color(&app->cfg, 84, 224, 140);
    uint32_t c_amber = ui_pack_color(&app->cfg, 255, 180, 74);
    uint32_t c_red = ui_pack_color(&app->cfg, 242, 92, 96);
    uint32_t c_cyan = ui_pack_color(&app->cfg, 96, 216, 242);

    char date_buf[16];
    char time_buf[16];
    char pct_buf[8];
    char val_buf[24];
    int p;
    char sep = (frame_idx % 2 == 0) ? ':' : ' ';

    /* Top Date, USB/BAT Badge & Clock Card */
    draw_rounded_card(app, 10, 8, 220, 52, c_card, c_border, 1);

    p = 0;
    p = append_uint_pad(date_buf, p, sizeof(date_buf), (uint32_t)now_time->year, 4, '0');
    date_buf[p++] = '-';
    p = append_uint_pad(date_buf, p, sizeof(date_buf), (uint32_t)now_time->month, 2, '0');
    date_buf[p++] = '-';
    append_uint_pad(date_buf, p, sizeof(date_buf), (uint32_t)now_time->day, 2, '0');
    draw_text(app, 20, 14, date_buf, 1, c_muted, 0, 0);

    {
        const char *badge = t->usb_online ? "USB" : "BAT";
        uint32_t badge_col = t->usb_online ? c_cyan : c_amber;
        int bw = ui_text_width(badge, 1);
        draw_rounded_card(app, 184, 12, 36, 13, c_card_alt, badge_col, 1);
        draw_text(app, 184 + (36 - bw) / 2, 15, badge, 1, badge_col, 0, 0);
    }

    p = 0;
    p = append_uint_pad(time_buf, p, sizeof(time_buf), (uint32_t)now_time->hour, 2, '0');
    time_buf[p++] = sep;
    p = append_uint_pad(time_buf, p, sizeof(time_buf), (uint32_t)now_time->minute, 2, '0');
    time_buf[p++] = sep;
    append_uint_pad(time_buf, p, sizeof(time_buf), (uint32_t)now_time->second, 2, '0');
    {
        int tw = ui_text_width(time_buf, 3);
        draw_text(app, (SCREEN_W - tw) / 2, 30, time_buf, 3, c_white, c_shadow, 1);
    }

    /* Animated Battery Gauge */
    {
        int bx = 50, by = 68, gw = 134, gh = 42;
        int is_charging = (t->status == STATUS_CHARGING);
        int disp_pct;
        uint32_t bar_col;

        draw_rounded_card(app, bx - 3, by - 3, gw + 6, gh + 6, c_batt_bg, c_batt_border, 1);
        fill_rect(app, bx + gw + 3, by + 11, 7, 20, c_batt_border);

        if (!t->found) {
            disp_pct = 0;
            bar_col = c_red;
        } else if (is_charging) {
            int phase = (int)(frame_idx % 4) * 10;
            if (t->cap_pct < 96) {
                disp_pct = t->cap_pct - 15 + phase;
                if (disp_pct < 12) disp_pct = 12;
                if (disp_pct > 100) disp_pct = 100;
            } else {
                disp_pct = 86 + (int)(frame_idx % 2) * 14;
            }
            bar_col = c_green;
        } else {
            disp_pct = t->cap_pct;
            bar_col = (t->cap_pct > 40) ? c_green : ((t->cap_pct > 20) ? c_amber : c_red);
        }

        {
            int inner_w = gw - 8;
            int fill_w = (inner_w * disp_pct) / 100;
            if (fill_w > 0) {
                fill_rect(app, bx + 4, by + 4, fill_w, gh - 8, bar_col);
            }
        }

        if (t->found) {
            p = append_uint_pad(pct_buf, 0, sizeof(pct_buf), (uint32_t)t->cap_pct, 1, '0');
            append_str(pct_buf, p, sizeof(pct_buf), "%");
        } else {
            append_str(pct_buf, 0, sizeof(pct_buf), "--%");
        }
        {
            int pw = ui_text_width(pct_buf, 2);
            draw_text(app, bx + (gw - pw) / 2, by + 14, pct_buf, 2, c_white, c_shadow, 1);
        }
    }

    /* Telemetry Data Card */
    draw_rounded_card(app, 10, 118, 220, 96, c_card, c_border, 1);

    {
        uint32_t stat_col;
        if (!t->found) {
            stat_col = c_red;
        } else if (t->status == STATUS_CHARGING || t->status == STATUS_FULL) {
            stat_col = c_green;
        } else if (t->cap_pct <= 20) {
            stat_col = c_red;
        } else {
            stat_col = c_amber;
        }
        draw_kv_row(app, 126, "STATE", status_label(t->status), c_muted, stat_col);
    }

    p = append_fixed3(val_buf, 0, sizeof(val_buf), t->volt_mv);
    append_str(val_buf, p, sizeof(val_buf), " V");
    draw_kv_row(app, 148, "VOLT", val_buf, c_muted, c_gold);

    {
        uint32_t flow_col;
        if (t->curr_ma > 0) {
            p = append_sint(val_buf, 0, sizeof(val_buf), t->curr_ma, 1);
            append_str(val_buf, p, sizeof(val_buf), "mA IN");
            flow_col = c_green;
        } else if (t->curr_ma < 0) {
            p = append_sint(val_buf, 0, sizeof(val_buf), t->curr_ma, 0);
            append_str(val_buf, p, sizeof(val_buf), "mA OUT");
            flow_col = c_amber;
        } else {
            append_str(val_buf, 0, sizeof(val_buf), "0 mA");
            flow_col = c_cyan;
        }
        draw_kv_row(app, 170, "FLOW", val_buf, c_muted, flow_col);
    }

    {
        int32_t pwr_centi_w = (t->power_mw + 5) / 10;
        p = append_fixed2(val_buf, 0, sizeof(val_buf), pwr_centi_w, 0);
        if (t->has_temp) {
            int32_t deg_c = (t->temp_tenths_c + (t->temp_tenths_c >= 0 ? 5 : -5)) / 10;
            p = append_str(val_buf, p, sizeof(val_buf), "W ");
            p = append_sint(val_buf, p, sizeof(val_buf), deg_c, 0);
            append_str(val_buf, p, sizeof(val_buf), "*C");
        } else {
            append_str(val_buf, p, sizeof(val_buf), " W");
        }
        draw_kv_row(app, 192, "POWER", val_buf, c_muted, c_cyan);
    }

    {
        const char *hint = "< > GRAPH   BTN:EXIT";
        int hw = ui_text_width(hint, 1);
        draw_text(app, (SCREEN_W - hw) / 2, 224, hint, 1, c_muted, 0, 0);
    }
}

static void render_graph(BatteryApp *app, const Telemetry *t, uint32_t now_ms) {
    uint32_t c_card = ui_pack_color(&app->cfg, 17, 29, 43);
    uint32_t c_border = ui_pack_color(&app->cfg, 70, 108, 138);
    uint32_t c_batt_bg = ui_pack_color(&app->cfg, 12, 22, 32);
    uint32_t c_white = ui_pack_color(&app->cfg, 244, 248, 252);
    uint32_t c_shadow = ui_pack_color(&app->cfg, 10, 16, 24);
    uint32_t c_muted = ui_pack_color(&app->cfg, 152, 184, 208);
    uint32_t c_gold = ui_pack_color(&app->cfg, 255, 214, 102);
    uint32_t c_green = ui_pack_color(&app->cfg, 84, 224, 140);
    uint32_t c_amber = ui_pack_color(&app->cfg, 255, 180, 74);
    uint32_t c_cyan = ui_pack_color(&app->cfg, 96, 216, 242);
    uint32_t c_grid = ui_pack_color(&app->cfg, 34, 54, 74);

    char buf[40];
    int p;
    uint32_t elapsed_s = (now_ms - app->start_ms) / 1000;
    uint32_t mins = elapsed_s / 60;
    uint32_t secs = elapsed_s % 60;

    draw_text(app, 12, 10, "LIVE TELEMETRY", 2, c_white, c_shadow, 1);
    p = append_uint_pad(buf, 0, sizeof(buf), mins, 2, '0');
    buf[p++] = ':';
    append_uint_pad(buf, p, sizeof(buf), secs, 2, '0');
    draw_text(app, 228 - ui_text_width(buf, 1), 13, buf, 1, c_muted, 0, 0);

    /* Voltage sparkline card */
    draw_rounded_card(app, 10, 30, 220, 86, c_card, c_border, 1);
    draw_text(app, 18, 36, "VOLT", 1, c_muted, 0, 0);
    p = append_fixed3(buf, 0, sizeof(buf), t->volt_mv);
    append_str(buf, p, sizeof(buf), "V");
    draw_text(app, 222 - ui_text_width(buf, 1), 36, buf, 1, c_gold, 0, 0);

    draw_sparkline(app, 18, 48, 204, 50, app->volt_hist, app->hist_count,
                   c_gold, c_batt_bg, c_grid, c_border, 100, 0);

    if (app->has_minmax) {
        p = append_str(buf, 0, sizeof(buf), "MIN ");
        p = append_fixed2(buf, p, sizeof(buf), (app->min_volt_mv + 5) / 10, 0);
        p = append_str(buf, p, sizeof(buf), "V   MAX ");
        p = append_fixed2(buf, p, sizeof(buf), (app->max_volt_mv + 5) / 10, 0);
        append_str(buf, p, sizeof(buf), "V");
    } else {
        append_str(buf, 0, sizeof(buf), "WAITING FOR SAMPLES");
    }
    draw_text(app, 18, 104, buf, 1, c_muted, 0, 0);

    /* Current sparkline card */
    draw_rounded_card(app, 10, 122, 220, 74, c_card, c_border, 1);
    {
        /* session_uahs is in mA*ms; divide by 36000 for centi-mAh (0.01 mAh) */
        int32_t centi_mah = (int32_t)(app->session_uahs / 36000);
        p = append_str(buf, 0, sizeof(buf), "NET ");
        p = append_fixed2(buf, p, sizeof(buf), centi_mah, 1);
        append_str(buf, p, sizeof(buf), "mAh");
        draw_text(app, 18, 128, buf, 1, c_muted, 0, 0);
    }

    {
        uint32_t c_col = (t->curr_ma >= 0) ? c_green : c_amber;
        p = append_sint(buf, 0, sizeof(buf), t->curr_ma, 1);
        if (t->curr_ma == 0) {
            append_str(buf, 0, sizeof(buf), "+0mA");
        } else {
            append_str(buf, p, sizeof(buf), "mA");
        }
        draw_text(app, 222 - ui_text_width(buf, 1), 128, buf, 1, c_col, 0, 0);

        draw_sparkline(app, 18, 140, 204, 48, app->curr_hist, app->hist_count,
                       c_col, c_batt_bg, c_grid, c_border, 50, 1);
    }

    /* Supplies strip */
    {
        int i = 0;
        p = append_str(buf, 0, sizeof(buf), "SYS:");
        while (t->supply[i] && i < 18 && p < (int)sizeof(buf) - 1) {
            buf[p++] = to_upper(t->supply[i++]);
        }
        buf[p] = '\0';
        draw_text(app, 12, 204, buf, 1, c_muted, 0, 0);
    }
    {
        const char *usb_txt = t->usb_online ? "USB:ON" : "USB:OFF";
        uint32_t usb_col = t->usb_online ? c_cyan : c_muted;
        draw_text(app, 228 - ui_text_width(usb_txt, 1), 204, usb_txt, 1, usb_col, 0, 0);
    }

    {
        const char *hint = "< > MAIN    BTN:EXIT";
        int hw = ui_text_width(hint, 1);
        draw_text(app, (SCREEN_W - hw) / 2, 224, hint, 1, c_muted, 0, 0);
    }
}

void ui_render_frame(BatteryApp *app, const Telemetry *t, uint32_t frame_idx,
                     const CivilTime *now_time, uint32_t now_ms) {
    mem_copy(app->fb_buf, app->bg_buf, (size_t)(SCREEN_W * SCREEN_H * app->cfg.bpp_bytes));
    if (app->page == 0) {
        render_dashboard(app, t, frame_idx, now_time);
    } else {
        render_graph(app, t, now_ms);
    }
}
