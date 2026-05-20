# Distance Vector Router

A Distance Vector routing node implementation (RIP-like) written in C.

University project for **Computer Networks** course.

## How it works

Every 5 seconds the router broadcasts its routing table to all directly connected neighbors via UDP (port 54321). Incoming distance vectors are processed using the Bellman-Ford algorithm to update the local routing table.

**Features:**
- dead interface detection via `sendto` failures
- route aging — after 3 silent turns a route becomes `unreachable`, removed after 4 more
- infinity = 16 (RIP convention), count-to-infinity protection

## Build & run

```bash
make
./router
```

Configuration is read from `stdin`:

```
<number of interfaces>
<ip>/<prefix> distance <cost>
...
```

Example:
```
2
192.168.1.1/24 distance 1
10.0.0.1/8 distance 2
```

## Structure

| File | Contents |
|------|----------|
| `main.c` | main loop, `select`, routing table output |
| `net.c` | UDP datagram send/receive |
| `router.c` | table updates, route aging |
| `globals.h` | `interface` and `route` structs, config constants |
