# Adaptive Mesh NoC simulator

## Compile and run
```bash
gcc -std=c11 -Wall -Wextra -O2 main.c mesh.c route.c -o adaptive_mesh.exe
./adaptive_mesh.exe
```
On Windows, run `adaptive_mesh.exe`.

## Features
- Interactive mesh rows/columns (1..32), failed-router injection, and menu-driven unicast, multicast, broadcast, router failure/restoration, mesh display, and statistics.
- User enters an integer payload from 0 to 65535. Values below 16 bits are zero-padded and transmitted as exactly 16 bits, MSB first.
- Per hop: one REQUEST clock cycle; receiver checks its four-packet receive buffer; if space is available, it sends ACK in the next cycle; then the 16 data bits transfer one per clock cycle.
- Store-and-forward: the next hop starts only after the complete 16-bit packet has arrived.
- Adaptive route search excludes failed routers and selects a valid shortest path when one exists.
- Displays each packet route, attempted and delivered communications, total simulated cycles, average latency per attempted communication, minimum latency, and maximum latency.

## A-RiCoBiT reference parameters carried over
- 128-bit send register
- 16-bit flit
- 4-packet send buffer and 4-packet receive buffer capacity
- 16-flit interim queue
- CRC-16-CCITT helper was part of the earlier package; this version's 16-bit integer payload is not CRC-appended or checked.

## Timing and scope
One hop costs 18 cycles for a 16-bit payload: 1 REQUEST + 1 ACK + 16 data-bit cycles. Therefore a two-hop transfer costs 36 cycles in this model. The reported total cycles are accumulated across attempted communications. Failed route discovery is counted as a one-cycle failed attempt.

The receive-buffer check withholds ACK if all four receive slots are occupied. Since this baseline processes one communication at a time, it reports a blocked attempt rather than simulating a concurrent packet draining the buffer. This is a software-level protocol model, not RTL or measured hardware timing. Multicast and broadcast use independent per-destination copies, not shared-tree replication.
