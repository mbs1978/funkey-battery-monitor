#include "sys_arm_linux.h"
#include "ui_core.h"

#define FBIOGET_VSCREENINFO 0x4600
#define KDSETMODE           0x4B3A
#define KD_TEXT             0
#define KD_GRAPHICS         1

#define EV_KEY     1
/* Standard Linux arrow keys */
#define KEY_UP     103
#define KEY_LEFT   105
#define KEY_RIGHT  106
#define KEY_DOWN   108
#define KEY_POWER  116
/* FunKey-OS fkgpiod / gpio-keys letter keycodes */
#define KEY_R      19
#define KEY_U      22
#define KEY_D      32
#define KEY_K      37 /* FN modifier */
#define KEY_L      38
#define KEY_N      49 /* R shoulder */
#define KEY_M      50 /* L shoulder */

#define MAX_EV_FDS 8

static BatteryApp g_app;

void *memset(void *dst, int c, size_t n) {
    uint8_t *d = (uint8_t *)dst;
    size_t i;
    for (i = 0; i < n; i++) d[i] = (uint8_t)c;
    return dst;
}

void *memcpy(void *dst, const void *src, size_t n) {
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    size_t i;
    for (i = 0; i < n; i++) d[i] = s[i];
    return dst;
}

void *memmove(void *dst, const void *src, size_t n) {
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    size_t i;
    if (d < s) {
        for (i = 0; i < n; i++) d[i] = s[i];
    } else if (d > s) {
        for (i = n; i > 0; i--) d[i - 1] = s[i - 1];
    }
    return dst;
}

size_t strlen(const char *s) {
    size_t n = 0;
    while (s[n]) n++;
    return n;
}

static void c_strcpy(char *dst, int cap, const char *src) {
    int i = 0;
    if (cap <= 0) return;
    while (src && src[i] && i < cap - 1) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void join_path(char *dst, int cap, const char *a, const char *b) {
    int i = 0, j = 0;
    while (a[i] && i < cap - 1) {
        dst[i] = a[i];
        i++;
    }
    if (i > 0 && dst[i - 1] != '/' && i < cap - 1) {
        dst[i++] = '/';
    }
    while (b[j] && i < cap - 1) {
        dst[i++] = b[j++];
    }
    dst[i] = '\0';
}

static int str_starts_with(const char *s, const char *prefix) {
    int i = 0;
    while (prefix[i]) {
        if (s[i] != prefix[i]) return 0;
        i++;
    }
    return 1;
}

static int read_small_file(const char *path, char *buf, int cap) {
    int fd = sys_open(path, O_RDONLY, 0);
    long n;
    if (fd < 0) return -1;
    n = sys_read(fd, buf, (size_t)(cap - 1));
    sys_close(fd);
    if (n < 0) return -1;
    buf[n] = '\0';
    return (int)n;
}

static int read_int64_file(const char *path, int64_t *out) {
    char buf[64];
    if (read_small_file(path, buf, sizeof(buf)) < 0) return 0;
    return ui_parse_int64(buf, out);
}

static uint32_t get_monotonic_ms(void) {
    struct linux_timespec ts;
    if (sys_clock_gettime(CLOCK_MONOTONIC, &ts) == 0) {
        return (uint32_t)((uint64_t)ts.tv_sec * 1000u + (uint64_t)(ts.tv_nsec / 1000000));
    }
    return 0;
}

static int64_t get_realtime_sec(void) {
    struct linux_timespec ts;
    if (sys_clock_gettime(CLOCK_REALTIME, &ts) == 0) {
        return (int64_t)ts.tv_sec;
    }
    return 0;
}

static void sleep_ms(uint32_t ms) {
    struct linux_timespec ts;
    ts.tv_sec = (int32_t)(ms / 1000u);
    ts.tv_nsec = (int32_t)((ms % 1000u) * 1000000u);
    sys_nanosleep(&ts);
}

static void detect_fb_config(int fb_fd, FBConfig *cfg) {
    uint8_t vinfo[160];
    int64_t sys_val;
    int i;

    cfg->width = SCREEN_W;
    cfg->height = SCREEN_H;
    cfg->bpp = 32;
    cfg->bpp_bytes = 4;
    cfg->stride = SCREEN_W * 4;
    cfg->yoffset = 0;
    cfg->r_off = 16;
    cfg->g_off = 8;
    cfg->b_off = 0;

    for (i = 0; i < 160; i++) vinfo[i] = 0;
    if (sys_ioctl(fb_fd, FBIOGET_VSCREENINFO, vinfo) == 0) {
        uint32_t *u = (uint32_t *)vinfo;
        uint32_t xres = u[0], yres = u[1], yoff = u[5], bits = u[6];
        uint32_t r_o = u[8], g_o = u[11], b_o = u[14];
        if (xres > 0 && yres > 0 && (bits == 16 || bits == 32)) {
            cfg->width = (int)xres;
            cfg->height = (int)yres;
            cfg->yoffset = (int)yoff;
            cfg->bpp = (int)bits;
            cfg->r_off = (int)r_o;
            cfg->g_off = (int)g_o;
            cfg->b_off = (int)b_o;
        }
    }

    if (read_int64_file("/sys/class/graphics/fb0/bits_per_pixel", &sys_val)) {
        if (sys_val == 16 || sys_val == 32) cfg->bpp = (int)sys_val;
    }

    cfg->bpp_bytes = (cfg->bpp == 16) ? 2 : 4;
    cfg->stride = cfg->width * cfg->bpp_bytes;

    if (read_int64_file("/sys/class/graphics/fb0/stride", &sys_val)) {
        if (sys_val >= cfg->width * cfg->bpp_bytes) {
            cfg->stride = (int)sys_val;
        }
    }
}

static void read_power_sysfs(Telemetry *t) {
    char dirbuf[2048];
    int dir_fd;
    char batt_path[128];
    char batt_name[32];
    int have_batt = 0;
    int batt_is_battery = 0;
    int usb_online = 0;

    t->found = 0;
    c_strcpy(t->supply, sizeof(t->supply), "NONE");
    t->volt_mv = 0;
    t->cap_pct = 0;
    t->status = STATUS_NO_SENSOR;
    t->curr_ma = 0;
    t->power_mw = 0;
    t->usb_online = 0;
    t->has_temp = 0;
    t->temp_tenths_c = 0;
    batt_path[0] = '\0';
    batt_name[0] = '\0';

    dir_fd = sys_open("/sys/class/power_supply", O_RDONLY, 0);
    if (dir_fd >= 0) {
        int nread;
        while ((nread = sys_getdents64(dir_fd, dirbuf, sizeof(dirbuf))) > 0) {
            int pos = 0;
            while (pos < nread) {
                struct linux_dirent64 *d = (struct linux_dirent64 *)(dirbuf + pos);
                if (d->d_name[0] != '.') {
                    char spath[128], fpath[160], buf[64];
                    int is_usb_or_ac = 0;
                    int is_batt_type = 0;
                    int64_t val = 0;

                    join_path(spath, sizeof(spath), "/sys/class/power_supply", d->d_name);
                    join_path(fpath, sizeof(fpath), spath, "type");
                    if (read_small_file(fpath, buf, sizeof(buf)) > 0) {
                        if (ui_str_contains_ci(buf, "USB") || ui_str_contains_ci(buf, "Mains")) {
                            is_usb_or_ac = 1;
                        }
                        if (ui_str_contains_ci(buf, "Battery")) {
                            is_batt_type = 1;
                        }
                    }
                    if (ui_str_contains_ci(d->d_name, "usb") || ui_str_contains_ci(d->d_name, "ac")) {
                        is_usb_or_ac = 1;
                    }
                    if (is_usb_or_ac) {
                        join_path(fpath, sizeof(fpath), spath, "online");
                        if (read_int64_file(fpath, &val) && val == 1) usb_online = 1;
                        join_path(fpath, sizeof(fpath), spath, "present");
                        if (read_int64_file(fpath, &val) && val == 1) usb_online = 1;
                    }

                    join_path(fpath, sizeof(fpath), spath, "voltage_now");
                    if (read_int64_file(fpath, &val)) {
                        int prefer = is_batt_type || ui_str_contains_ci(d->d_name, "bat");
                        if (!have_batt || (!batt_is_battery && prefer)) {
                            have_batt = 1;
                            batt_is_battery = prefer;
                            c_strcpy(batt_path, sizeof(batt_path), spath);
                            c_strcpy(batt_name, sizeof(batt_name), d->d_name);
                        }
                    }
                }
                pos += d->d_reclen;
            }
        }
        sys_close(dir_fd);
    }

    if (have_batt) {
        char fpath[160], buf[64];
        int64_t val = 0;

        t->found = 1;
        c_strcpy(t->supply, sizeof(t->supply), batt_name);

        join_path(fpath, sizeof(fpath), batt_path, "voltage_now");
        if (read_int64_file(fpath, &val)) {
            t->volt_mv = (int32_t)(val / 1000);
        }

        join_path(fpath, sizeof(fpath), batt_path, "capacity");
        if (read_int64_file(fpath, &val)) {
            if (val < 0) val = 0;
            if (val > 100) val = 100;
            t->cap_pct = (int32_t)val;
        } else {
            t->cap_pct = ui_fallback_capacity_from_mv(t->volt_mv);
        }

        join_path(fpath, sizeof(fpath), batt_path, "status");
        if (read_small_file(fpath, buf, sizeof(buf)) > 0) {
            t->status = ui_parse_status(buf);
        } else {
            t->status = STATUS_UNKNOWN;
        }

        join_path(fpath, sizeof(fpath), batt_path, "current_now");
        if (read_int64_file(fpath, &val)) {
            t->curr_ma = (int32_t)(val / 1000);
            if (t->status == STATUS_DISCHARGING && t->curr_ma > 0) {
                t->curr_ma = -t->curr_ma;
            } else if (t->status == STATUS_CHARGING && t->curr_ma < 0) {
                t->curr_ma = -t->curr_ma;
            }
        }

        {
            int32_t abs_ma = t->curr_ma < 0 ? -t->curr_ma : t->curr_ma;
            t->power_mw = (int32_t)(((int64_t)t->volt_mv * (int64_t)abs_ma) / 1000);
        }

        t->usb_online = usb_online || (t->status == STATUS_CHARGING);

        join_path(fpath, sizeof(fpath), batt_path, "temp");
        if (read_int64_file(fpath, &val)) {
            t->has_temp = 1;
            t->temp_tenths_c = (int32_t)val;
        }
    } else {
        t->usb_online = usb_online;
    }

    if (!t->has_temp) {
        int th_fd = sys_open("/sys/class/thermal", O_RDONLY, 0);
        if (th_fd >= 0) {
            int nread;
            while (!t->has_temp && (nread = sys_getdents64(th_fd, dirbuf, sizeof(dirbuf))) > 0) {
                int pos = 0;
                while (pos < nread) {
                    struct linux_dirent64 *d = (struct linux_dirent64 *)(dirbuf + pos);
                    if (str_starts_with(d->d_name, "thermal_zone")) {
                        char fpath[160];
                        int64_t val = 0;
                        join_path(fpath, sizeof(fpath), "/sys/class/thermal", d->d_name);
                        join_path(fpath, sizeof(fpath), fpath, "temp");
                        if (read_int64_file(fpath, &val) && val > -40000 && val < 150000) {
                            t->has_temp = 1;
                            t->temp_tenths_c = (val > 200 || val < -200)
                                ? (int32_t)(val / 100)
                                : (int32_t)(val * 10);
                            break;
                        }
                    }
                    pos += d->d_reclen;
                }
            }
            sys_close(th_fd);
        }
    }
}

static int open_input_devices(int fds[MAX_EV_FDS]) {
    char dirbuf[1024];
    uint8_t drain[512];
    int count = 0;
    int dir_fd = sys_open("/dev/input", O_RDONLY, 0);
    if (dir_fd < 0) return 0;

    for (;;) {
        int nread = sys_getdents64(dir_fd, dirbuf, sizeof(dirbuf));
        int pos = 0;
        if (nread <= 0) break;
        while (pos < nread && count < MAX_EV_FDS) {
            struct linux_dirent64 *d = (struct linux_dirent64 *)(dirbuf + pos);
            if (str_starts_with(d->d_name, "event")) {
                char p[64];
                int fd;
                join_path(p, sizeof(p), "/dev/input", d->d_name);
                fd = sys_open(p, O_RDONLY | O_NONBLOCK, 0);
                if (fd >= 0) {
                    while (sys_read(fd, drain, sizeof(drain)) > 0) {}
                    fds[count++] = fd;
                }
            }
            pos += d->d_reclen;
        }
    }
    sys_close(dir_fd);
    return count;
}

/* Returns 0=none, 1=left, 2=right, 3=exit */
static int poll_input(const int *fds, int nfds) {
    uint8_t buf[512];
    int i;
    for (i = 0; i < nfds; i++) {
        long n = sys_read(fds[i], buf, sizeof(buf));
        if (n >= 16) {
            long step = (n % 24 == 0 && n % 16 != 0) ? 24 : 16;
            long off = 0;
            for (; off + step <= n; off += step) {
                uint16_t ev_type, code;
                int32_t val;
                long hdr = (step == 24) ? 16 : 8;
                ev_type = (uint16_t)(buf[off + hdr] | ((uint16_t)buf[off + hdr + 1] << 8));
                code = (uint16_t)(buf[off + hdr + 2] | ((uint16_t)buf[off + hdr + 3] << 8));
                val = (int32_t)((uint32_t)buf[off + hdr + 4] |
                                ((uint32_t)buf[off + hdr + 5] << 8) |
                                ((uint32_t)buf[off + hdr + 6] << 16) |
                                ((uint32_t)buf[off + hdr + 7] << 24));
                if (ev_type == EV_KEY && val == 1) {
                    if (code == KEY_POWER || code == KEY_K) continue;
                    if (code == KEY_LEFT || code == KEY_UP ||
                        code == KEY_L || code == KEY_U || code == KEY_M) return 1;
                    if (code == KEY_RIGHT || code == KEY_DOWN ||
                        code == KEY_R || code == KEY_D || code == KEY_N) return 2;
                    return 3;
                }
            }
        }
    }
    return 0;
}

static void set_tty_graphics(int enable) {
    int tty_fd = sys_open("/dev/tty0", O_RDWR, 0);
    if (tty_fd >= 0) {
        sys_ioctl(tty_fd, KDSETMODE, (void *)(long)(enable ? KD_GRAPHICS : KD_TEXT));
        sys_close(tty_fd);
    }
}

static void flush_framebuffer(int fb_fd, const BatteryApp *app) {
    long base_off = (long)app->cfg.yoffset * (long)app->cfg.stride;
    int row_bytes = SCREEN_W * app->cfg.bpp_bytes;
    if (app->cfg.stride == row_bytes) {
        sys_lseek(fb_fd, base_off, SEEK_SET);
        sys_write(fb_fd, app->fb_buf, (size_t)(SCREEN_H * row_bytes));
    } else {
        int y;
        for (y = 0; y < SCREEN_H; y++) {
            sys_lseek(fb_fd, base_off + (long)y * (long)app->cfg.stride, SEEK_SET);
            sys_write(fb_fd, app->fb_buf + (size_t)y * (size_t)row_bytes, (size_t)row_bytes);
        }
    }
}

int c_main(unsigned long *sp) {
    int argc = (int)sp[0];
    const char **argv = (const char **)(sp + 1);
    int32_t tz_offset = 0;
    int fb_fd;
    int ev_fds[MAX_EV_FDS];
    int nfds;
    FBConfig cfg;
    uint32_t start_ms, last_draw_ms = 0, last_nav_ms = 0, frame_idx = 0;
    int has_drawn = 0;
    int i;

    if (argc >= 2 && argv[1]) {
        tz_offset = ui_parse_tz_offset(argv[1]);
    }

    fb_fd = sys_open("/dev/fb0", O_RDWR, 0);
    if (fb_fd < 0) {
        return 1;
    }

    detect_fb_config(fb_fd, &cfg);
    start_ms = get_monotonic_ms();
    ui_init_app(&g_app, &cfg, start_ms);
    nfds = open_input_devices(ev_fds);
    set_tty_graphics(1);

    for (;;) {
        uint32_t now_ms = get_monotonic_ms();
        int action = poll_input(ev_fds, nfds);
        if ((now_ms - start_ms) > 250u) {
            if (action == 3) break;
            if ((action == 1 || action == 2) && (now_ms - last_nav_ms) > 200u) {
                g_app.page = 1 - g_app.page;
                last_nav_ms = now_ms;
                has_drawn = 0;
            }
        }

        if (!has_drawn || (now_ms - last_draw_ms) >= 500u) {
            Telemetry t;
            CivilTime ct;
            int64_t now_epoch = get_realtime_sec() + (int64_t)tz_offset;
            ui_epoch_to_civil(now_epoch, &ct);
            read_power_sysfs(&t);
            ui_record_sample(&g_app, &t, now_ms);
            ui_render_frame(&g_app, &t, frame_idx, &ct, now_ms);
            flush_framebuffer(fb_fd, &g_app);
            frame_idx++;
            last_draw_ms = now_ms;
            has_drawn = 1;
        }

        sleep_ms(50);
    }

    set_tty_graphics(0);
    sys_close(fb_fd);
    for (i = 0; i < nfds; i++) {
        sys_close(ev_fds[i]);
    }
    return 0;
}

__attribute__((naked, section(".text._start")))
void _start(void) {
    __asm__ volatile(
        "mov r0, sp\n"
        "bic sp, sp, #7\n"
        "bl c_main\n"
        "mov r7, #248\n"
        "svc #0\n"
    );
}
