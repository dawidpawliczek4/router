// Dawid Pawliczek, 347081
#include <stdint.h>
#include "globals.h"


int find_interface_for_ip(uint32_t ip) {
    for (int i = 0; i < iface_count; i++) {
        if ((ip & interfaces[i].mask) == interfaces[i].network)
            return i;
    }
    return -1;
}


bool is_ip_our(uint32_t ip) {
    for (int i = 0; i < iface_count; i++) {
        if (interfaces[i].ip == ip)
            return true;
    }
    return false;
}


int find_route(uint32_t network, uint8_t prefix_len) {
    for (int i = 0; i < route_count; i++) {
        if (routing_table[i].network == network &&
            routing_table[i].prefix_len == prefix_len)
            return i;
    }
    return -1;
}


void remove_route(int idx) {
    routing_table[idx] = routing_table[--route_count];
}


void age_routes(void) {
    for (int i = 0; i < route_count; ) {
        struct route *r = &routing_table[i];

        if (r->is_direct) {
            if (r->distance >= INFINITY_DIST) {
                r->unreachable_turns++;
            }
            i++;
            continue;
        }

        r->turns_silent++;

        if (r->turns_silent >= SILENT_LIMIT) {
            r->distance = INFINITY_DIST;
        }

        if (r->distance >= INFINITY_DIST) {
            r->unreachable_turns++;
            if (r->unreachable_turns >= UNREACHABLE_EXPIRY) {
                remove_route(i);
                continue;
            }
        }

        i++;
    }
}
