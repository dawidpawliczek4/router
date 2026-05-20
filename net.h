// Dawid Pawliczek, 347081
#ifndef NET_H
#define NET_H

void broadcast_vector(int sockfd);
void receive_datagram(int sockfd);
int createSocketAndBind(void);

#endif
