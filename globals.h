// Dawid Pawliczek, 347081
#ifndef GLOBALS_H
#define GLOBALS_H

#include <stdbool.h>
#include <stdint.h>

#define MAX_INTERFACES 16
#define MAX_ROUTES 64
#define INFINITY_DIST 0xFFFFFFFFu
#define INF_THRESHOLD 16
#define TURN_SECONDS 5
#define SILENT_LIMIT 3
#define UNREACHABLE_EXPIRY 4
#define PORT 54321

struct interface {
    uint32_t ip;
    uint32_t network;
    uint32_t broadcast;
    uint32_t mask;
    uint8_t  prefix_len;
    uint32_t distance;
};

struct route {
    uint32_t network;
    uint8_t  prefix_len;
    uint32_t distance;
    uint32_t via_ip;
    bool     is_direct;
    int      turns_silent;
    int      unreachable_turns;
};

extern struct interface interfaces[];
extern int iface_count;
extern struct route routing_table[];
extern int route_count;

#endif
