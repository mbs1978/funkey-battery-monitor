#ifndef SYS_ARM_LINUX_H
#define SYS_ARM_LINUX_H

#include <stddef.h>
#include <stdint.h>

#define O_RDONLY   0
#define O_RDWR     2
#define O_NONBLOCK 04000

#define SEEK_SET   0

#define CLOCK_REALTIME  0
#define CLOCK_MONOTONIC 1

#define DT_DIR     4

struct linux_timespec {
    int32_t tv_sec;
    int32_t tv_nsec;
};

struct linux_dirent64 {
    uint64_t d_ino;
    int64_t  d_off;
    uint16_t d_reclen;
    uint8_t  d_type;
    char     d_name[];
};

static inline long sys_call1(long nr, long a0) {
    register long r7 __asm__("r7") = nr;
    register long r0 __asm__("r0") = a0;
    __asm__ volatile("svc #0" : "+r"(r0) : "r"(r7) : "memory");
    return r0;
}

static inline long sys_call2(long nr, long a0, long a1) {
    register long r7 __asm__("r7") = nr;
    register long r0 __asm__("r0") = a0;
    register long r1 __asm__("r1") = a1;
    __asm__ volatile("svc #0" : "+r"(r0) : "r"(r7), "r"(r1) : "memory");
    return r0;
}

static inline long sys_call3(long nr, long a0, long a1, long a2) {
    register long r7 __asm__("r7") = nr;
    register long r0 __asm__("r0") = a0;
    register long r1 __asm__("r1") = a1;
    register long r2 __asm__("r2") = a2;
    __asm__ volatile("svc #0" : "+r"(r0) : "r"(r7), "r"(r1), "r"(r2) : "memory");
    return r0;
}

static inline long sys_read(int fd, void *buf, size_t len) {
    return sys_call3(3, fd, (long)buf, (long)len);
}

static inline long sys_write(int fd, const void *buf, size_t len) {
    return sys_call3(4, fd, (long)buf, (long)len);
}

static inline int sys_open(const char *path, int flags, int mode) {
    return (int)sys_call3(5, (long)path, flags, mode);
}

static inline int sys_close(int fd) {
    return (int)sys_call1(6, fd);
}

static inline long sys_lseek(int fd, long offset, int whence) {
    return sys_call3(19, fd, offset, whence);
}

static inline int sys_ioctl(int fd, unsigned long req, void *arg) {
    return (int)sys_call3(54, fd, (long)req, (long)arg);
}

static inline int sys_nanosleep(const struct linux_timespec *req) {
    return (int)sys_call2(162, (long)req, 0);
}

static inline int sys_getdents64(int fd, void *dirp, size_t count) {
    return (int)sys_call3(217, fd, (long)dirp, (long)count);
}

static inline void __attribute__((noreturn)) sys_exit_group(int code) {
    sys_call1(248, code);
    for (;;) {}
}

static inline int sys_clock_gettime(int clk_id, struct linux_timespec *ts) {
    return (int)sys_call2(263, clk_id, (long)ts);
}

#endif
