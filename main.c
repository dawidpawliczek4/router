// Dawid Pawliczek, 347081
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/time.h>

#include "globals.h"
#include "net.h"
#include "router.h"


void print_routing_table(void) {
    printf("\n");
    for (int i = 0; i < route_count; i++) {
        struct route *r = &routing_table[i];

        uint32_t net = r->network;
        printf("%u.%u.%u.%u/%u ",
               (net >> 24) & 0xFF, (net >> 16) & 0xFF,
               (net >> 8) & 0xFF, net & 0xFF,
               r->prefix_len);

        if (r->distance >= INFINITY_DIST)
            printf("unreachable ");
        else
            printf("distance %u ", r->distance);

        if (r->is_direct) {
            printf("connected directly\n");
        } else {
            uint32_t via = r->via_ip;
            printf("via %u.%u.%u.%u\n",
                   (via >> 24) & 0xFF, (via >> 16) & 0xFF,
                   (via >> 8) & 0xFF, via & 0xFF);
        }
    }
    fflush(stdout);
}


long elapsed_ms(struct timeval *start) {
    struct timeval now;
    gettimeofday(&now, NULL);
    return (now.tv_sec - start->tv_sec) * 1000L +
           (now.tv_usec - start->tv_usec) / 1000L;
}


void read_iface(void) {
    int a, b, c, d, prefix_len, dist;
    scanf("%d.%d.%d.%d/%d distance %d", &a, &b, &c, &d, &prefix_len, &dist);

    uint32_t ip = ((uint32_t)a << 24) | ((uint32_t)b << 16)
                | ((uint32_t)c << 8)   | (uint32_t)d;
    uint32_t mask = prefix_len == 0 ? 0 : (~0u << (32 - prefix_len));
    uint32_t network = ip & mask;
    uint32_t broadcast = network | ~mask;

    interfaces[iface_count++] = (struct interface){
        .ip = ip,
        .network = network,
        .broadcast = broadcast,
        .mask = mask,
        .prefix_len = prefix_len,
        .distance = dist,
    };

    routing_table[route_count++] = (struct route){
        .network = network,
        .prefix_len = prefix_len,
        .distance = dist,
        .via_ip = 0,
        .is_direct = true,
        .turns_silent = 0,
        .unreachable_turns = 0,
    };
}


int main(void) {

    int n;
    scanf("%d", &n);

    for (int i = 0; i < n; i++) {
        read_iface();
    }

    int sockfd = createSocketAndBind();

    struct timeval turn_start;
    if (gettimeofday(&turn_start, NULL) < 0) {
        perror("gettimeofday");
        exit(1);
    }

    while (true) {
        long remaining = TURN_SECONDS * 1000L - elapsed_ms(&turn_start); // Czas do konca tury
        if (remaining <= 0) {
            remaining = 0;
        }

        struct timeval timeout = {
            .tv_sec = remaining / 1000,
            .tv_usec = (remaining % 1000) * 1000,
        };

        fd_set fds;
        FD_ZERO(&fds);
        FD_SET(sockfd, &fds);

        int ready = select(sockfd + 1, &fds, NULL, NULL, &timeout);
        if (ready < 0) {
            perror("select");
            continue;
        }

        if (ready > 0) {
            receive_datagram(sockfd);
        }

        if (elapsed_ms(&turn_start) >= TURN_SECONDS * 1000L) { // Koniec tury
            broadcast_vector(sockfd);
            print_routing_table();
            age_routes();
            if (gettimeofday(&turn_start, NULL) < 0) {
                perror("gettimeofday");
                exit(1);
            }
        }
    }
}