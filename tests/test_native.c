#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../src/native/ui_core.h"

static void write_ppm_32(const char *path, const BatteryApp *app) {
    FILE *f = fopen(path, "wb");
    int x, y;
    assert(f != NULL);
    fprintf(f, "P6\n%d %d\n255\n", SCREEN_W, SCREEN_H);
    for (y = 0; y < SCREEN_H; y++) {
        for (x = 0; x < SCREEN_W; x++) {
            const uint8_t *p = app->fb_buf + (y * SCREEN_W + x) * 4;
            /* BGRA -> RGB */
            uint8_t rgb[3] = {p[2], p[1], p[0]};
            fwrite(rgb, 1, 3, f);
        }
    }
    fclose(f);
}

int main(void) {
    CivilTime ct;
    FBConfig cfg32 = {SCREEN_W, SCREEN_H, 32, 4, SCREEN_W * 4, 0, 16, 8, 0};
    FBConfig cfg16 = {SCREEN_W, SCREEN_H, 16, 2, SCREEN_W * 2, 0, 11, 5, 0};
    static BatteryApp app;
    Telemetry t;
    int64_t val = 0;

    /* 1. TZ offset & civil time conversion */
    assert(ui_parse_tz_offset("-0500") == -18000);
    assert(ui_parse_tz_offset("+0530") == 19800);
    assert(ui_parse_tz_offset("invalid") == 0);

    /* 2026-12-16 01:48:30 UTC - 5h = 2026-12-15 20:48:30 */
    ui_epoch_to_civil(1797385710LL - 18000LL, &ct);
    assert(ct.year == 2026 && ct.month == 12 && ct.day == 15);
    assert(ct.hour == 20 && ct.minute == 48 && ct.second == 30);

    /* 2. Parsing helpers */
    assert(ui_parse_int64("  -310000\n", &val) && val == -310000);
    assert(ui_parse_status("Discharging\n") == STATUS_DISCHARGING);
    assert(ui_parse_status("Charging\n") == STATUS_CHARGING);
    assert(ui_parse_status("Not charging\n") == STATUS_NOT_CHARGING);
    assert(ui_parse_status("Full\n") == STATUS_FULL);
    assert(ui_fallback_capacity_from_mv(4150) == 100);
    assert(ui_fallback_capacity_from_mv(3300) == 0);

    /* 3. Pixel packing */
    assert((ui_pack_color(&cfg16, 255, 0, 0) & 0xFFFFu) == 0xF800u);
    assert(ui_pack_color(&cfg32, 10, 20, 30) == 0xFF0A141Eu);

    /* 4. App rendering & mAh integration in both 32bpp and 16bpp */
    memset(&t, 0, sizeof(t));
    t.found = 1;
    strcpy(t.supply, "axp20x-battery");
    t.volt_mv = 3912;
    t.cap_pct = 75;
    t.status = STATUS_CHARGING;
    t.curr_ma = 450;
    t.power_mw = 1760;
    t.usb_online = 1;
    t.has_temp = 1;
    t.temp_tenths_c = 350;

    ui_init_app(&app, &cfg32, 10000u);
    ui_record_sample(&app, &t, 10000u);
    ui_record_sample(&app, &t, 19000u); /* 9s at 450 mA => 112 centi-mAh */
    assert(app.session_uahs / 36000 == 112);

    ui_render_frame(&app, &t, 0, &ct, 19000u);
    write_ppm_32("/tmp/c_preview_dash.ppm", &app);
    app.page = 1;
    ui_render_frame(&app, &t, 1, &ct, 19000u);
    write_ppm_32("/tmp/c_preview_graph.ppm", &app);

    ui_init_app(&app, &cfg16, 10000u);
    ui_record_sample(&app, &t, 10000u);
    ui_render_frame(&app, &t, 0, &ct, 10000u);
    app.page = 1;
    ui_render_frame(&app, &t, 1, &ct, 10000u);

    printf("All native C tests passed!\n");
    return 0;
}
