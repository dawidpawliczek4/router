// Dawid Pawliczek, 347081
#ifndef ROUTER_H
#define ROUTER_H

#include <stdint.h>
#include <stdbool.h>

int find_interface_for_ip(uint32_t ip);
bool is_ip_our(uint32_t ip);
int find_route(uint32_t network, uint8_t prefix_len);
void remove_route(int idx);
void age_routes(void);

#endif
