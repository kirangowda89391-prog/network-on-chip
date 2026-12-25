#ifndef MESH_H
#define MESH_H
#define MAX_DIM 32
#define MAX_NODES (MAX_DIM * MAX_DIM)
#define PORTS 4
/* Common A-RiCoBiT reference parameters retained for fair comparison. */
#define SEND_REGISTER_BITS 128
#define FLIT_BITS 16
#define TX_BUFFER_PACKETS 4
#define RX_BUFFER_PACKETS 4
#define INTERIM_QUEUE_FLITS 16
enum { NORTH=0, EAST=1, SOUTH=2, WEST=3 };
typedef struct {
    int neighbor[PORTS];
    int failed;
    int rx_packets; /* simulated receive-buffer occupancy */
    unsigned long busy_events, choke_events;
} Router;
typedef struct { int rows, cols, count; Router r[MAX_NODES]; } Mesh;
int mesh_init(Mesh *m, int rows, int cols);
int mesh_neighbor(const Mesh *m, int node, int port);
int mesh_fail(Mesh *m, int node);
int mesh_restore(Mesh *m, int node);
const char *port_name(int p);
#endif
