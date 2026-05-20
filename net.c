// Dawid Pawliczek, 347081
#include <stdint.h>
#include <string.h>
#include <sys/socket.h>
#include <stdlib.h>
#include <unistd.h>
#include <netinet/in.h>
#include <stdio.h>

#include "globals.h"
#include "net.h"
#include "router.h"


// Private

void pack_datagram(uint8_t dgram[9], uint32_t network, uint8_t prefix_len, uint32_t distance) {
    uint32_t net_be = htonl(network);
    uint32_t dist_be = htonl(distance);
    memcpy(dgram, &net_be, 4);
    dgram[4] = prefix_len;
    memcpy(dgram + 5, &dist_be, 4);
}

void unpack_datagram(const uint8_t dgram[9], uint32_t *network, uint8_t *prefix_len, uint32_t *distance) {
    uint32_t net_be, dist_be;
    memcpy(&net_be, dgram, 4);
    memcpy(&dist_be, dgram + 5, 4);
    *network = ntohl(net_be);
    *prefix_len = dgram[4];
    *distance = ntohl(dist_be);
}


// Public

void broadcast_vector(int sockfd) {
    for (int i = 0; i < iface_count; i++) {
        struct sockaddr_in dest;
        memset(&dest, 0, sizeof(dest));
        dest.sin_family = AF_INET;
        dest.sin_port = htons(PORT);
        dest.sin_addr.s_addr = htonl(interfaces[i].broadcast);

        bool any_sent = false;
        bool any_failed = false;

        for (int j = 0; j < route_count; j++) {
            // Przestajemy rozglaszac nieosiagalne bezposrednie sieci po kilku turach
            if (routing_table[j].is_direct &&
                routing_table[j].distance >= INFINITY_DIST &&
                routing_table[j].unreachable_turns >= UNREACHABLE_EXPIRY) {
                continue;
            }

            uint8_t dgram[9];
            pack_datagram(dgram, routing_table[j].network,
                          routing_table[j].prefix_len,
                          routing_table[j].distance);

            if (sendto(sockfd, dgram, 9, 0,
                       (struct sockaddr *)&dest, sizeof(dest)) < 0) {
                any_failed = true;
            } else {
                any_sent = true;
            }
        }

        // Aktualizuj bezposredni route na podstawie wynikow sendto
        int dir_idx = find_route(interfaces[i].network, interfaces[i].prefix_len);
        if (dir_idx < 0)
            continue;

        if (any_failed && !any_sent) {
            // Wszystkie sendto sie nie powiodly - interfejs nieaktywny
            routing_table[dir_idx].distance = INFINITY_DIST;
        } else if (any_sent && routing_table[dir_idx].distance >= INFINITY_DIST) {
            // Interfejs wrocil lub nie zmienil osiagalnosci - zapisz oryginalna odleglosc
            routing_table[dir_idx].distance = interfaces[i].distance;
            routing_table[dir_idx].unreachable_turns = 0;
        }
    }
}

void receive_datagram(int sockfd) {
    // 1. Przyjmij datagram od sendera (czyli jego jeden wpis w tablicy routingu)
    // 2. Oblicz nowa odleglosc
    // 3. Zaaktualizuj tablice routingu jesli trasa jest lepsza lub nowy destination lub aktualny route jest przez sendera datagramu

    uint8_t dgram[9];
    struct sockaddr_in sender;
    socklen_t sender_len = sizeof(sender);

    ssize_t received = recvfrom(sockfd, dgram, sizeof(dgram), 0,
                                (struct sockaddr *)&sender, &sender_len);
    if (received < 0) {
        perror("recvfrom");
        return;
    }
    if (received != 9)
        return;

    uint32_t sender_ip = ntohl(sender.sin_addr.s_addr);

    if (is_ip_our(sender_ip))
        return; // Nie aktualizujemy tablicy routingu na podstawie własnych datagramów

    int iface_idx = find_interface_for_ip(sender_ip);
    if (iface_idx < 0)
        return;

    // Jesli otrzymalismy datagram z sieci, ktorej interfejs byl nieaktywny,
    // to znaczy ze interfejs wrocil - przywracamy oryginalna odleglosc
    int direct_idx = find_route(interfaces[iface_idx].network,
                                interfaces[iface_idx].prefix_len);
    if (direct_idx >= 0 && routing_table[direct_idx].is_direct &&
        routing_table[direct_idx].distance >= INFINITY_DIST) {
        routing_table[direct_idx].distance = interfaces[iface_idx].distance;
        routing_table[direct_idx].unreachable_turns = 0;
    }

    uint32_t recv_network, recv_distance;
    uint8_t  recv_prefix;
    unpack_datagram(dgram, &recv_network, &recv_prefix, &recv_distance);

    uint32_t new_dist;
    if (recv_distance >= INFINITY_DIST || interfaces[iface_idx].distance >= INFINITY_DIST) {
        new_dist = INFINITY_DIST;
    } else {
        new_dist = recv_distance + interfaces[iface_idx].distance;
        if (new_dist >= INF_THRESHOLD)
            new_dist = INFINITY_DIST;
    }

    int idx = find_route(recv_network, recv_prefix);

    if (idx >= 0) {
        if (routing_table[idx].via_ip == sender_ip) {
            routing_table[idx].distance = new_dist;
            routing_table[idx].turns_silent = 0;
            if (new_dist < INFINITY_DIST)
                routing_table[idx].unreachable_turns = 0;
        } else if (new_dist < routing_table[idx].distance) {
            routing_table[idx].distance = new_dist;
            routing_table[idx].via_ip = sender_ip;
            routing_table[idx].turns_silent = 0;
            routing_table[idx].unreachable_turns = 0;
        }
    } else if (new_dist < INFINITY_DIST) {
        routing_table[route_count++] = (struct route){
            .network = recv_network,
            .prefix_len = recv_prefix,
            .distance = new_dist,
            .via_ip = sender_ip,
            .is_direct = false,
            .turns_silent = 0,
            .unreachable_turns = 0,
        };
    }
}

int createSocketAndBind(void) {
    int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        perror("socket");
        exit(1);
    }

    // Enable broadcast communication
    int broadcastEnable = 1;
    if (setsockopt(sockfd, SOL_SOCKET, SO_BROADCAST, &broadcastEnable, sizeof(broadcastEnable)) < 0) {
        perror("setsockopt");
        exit(1);
    }

    struct sockaddr_in bind_addr;
    memset(&bind_addr, 0, sizeof(bind_addr));
    bind_addr.sin_family = AF_INET;
    bind_addr.sin_port = htons(PORT);
    bind_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    if (bind(sockfd, (struct sockaddr *)&bind_addr, sizeof(bind_addr)) < 0) {
        perror("bind");
        exit(1);
    }
    return sockfd;
}