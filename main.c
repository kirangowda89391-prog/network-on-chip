#include "mesh.h"
#include "route.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define MAX_PAYLOAD_BYTES 2 /* pad/accept data up to 16 bits */
#define MAX_BITS 16
typedef struct { unsigned long total, min, max; unsigned attempted, delivered; } Metrics;

static int ask(const char *s,int lo,int hi){
    int x,ch;for(;;){printf("%s",s);if(scanf("%d",&x)==1&&x>=lo&&x<=hi)return x;
    printf("Enter a value from %d to %d.\n",lo,hi);while((ch=getchar())!='\n'&&ch!=EOF){}}
}
static void show_mesh(const Mesh *m){
    puts("\nMesh (XX = failed router):");
    for(int r=0;r<m->rows;r++){for(int c=0;c<m->cols;c++){int n=r*m->cols+c;if(m->r[n].failed)printf(" XX ");else printf("%3d ",n);}putchar('\n');}
}
static void show_path(const int *path,int hops){for(int i=0;i<=hops;i++)printf("%s%d",i?" -> ":"",path[i]);putchar('\n');}
static int port_between(const Mesh *m,int u,int v){for(int p=0;p<PORTS;p++)if(mesh_neighbor(m,u,p)==v)return p;return -1;}
static void metrics_attempt(Metrics *m,unsigned long latency,int delivered){
    if(m->attempted==0){m->min=latency;m->max=latency;}
    else {if(latency<m->min)m->min=latency;if(latency>m->max)m->max=latency;}
    m->attempted++;m->total+=latency;if(delivered)m->delivered++;
}
static void print_metrics(const Metrics *m){
    puts("\n--- Latency statistics ---");
    printf("Attempted communications: %u\n",m->attempted);
    printf("Successfully delivered:   %u\n",m->delivered);
    printf("Total simulated cycles:   %lu\n",m->total);
    if(m->attempted){
        printf("Average latency/attempt:  %.2f cycles\n",(double)m->total/m->attempted);
        printf("Minimum latency:          %lu cycles\n",m->min);
        printf("Maximum latency:          %lu cycles\n",m->max);
    }else puts("No communication attempts yet.");
}
static void get_16bit_data(unsigned char bits[MAX_BITS]){
    unsigned long value;int width;
    printf("Enter an integer payload (0..65535): ");
    while(scanf("%lu",&value)!=1||value>65535UL){
        int ch;printf("Invalid value. Enter 0..65535: ");while((ch=getchar())!='\n'&&ch!=EOF){}
    }
    width=16;
    for(int i=0;i<width;i++)bits[i]=(unsigned char)((value>>(15-i))&1UL);
    printf("Payload padded/represented as 16 bits (MSB first): ");
    for(int i=0;i<16;i++) printf("%u", bits[i]);
    putchar('\n');
}
/* One transfer attempt along a route. Each hop:
   Request cycle -> receiver checks RX packet slots -> ACK or NACK/wait.
   On ACK, 16 payload bits transfer one bit per clock cycle.
   The complete 16-bit packet is buffered before the next hop starts (store-and-forward). */
static int send_path(Mesh *m,int *path,int hops,const unsigned char bits[MAX_BITS],
                     unsigned long *clock,int verbose,unsigned long *latency){
    unsigned long start=*clock;
    for(int h=0;h<hops;h++){
        int u=path[h],v=path[h+1],p=port_between(m,u,v);
        if(p<0||m->r[u].failed||m->r[v].failed){puts("Route invalidated by a failed router/link.");*latency=*clock-start+1;return 0;}
        printf("\nHop %d: %d --%s--> %d\n",h+1,u,port_name(p),v);
        ++*clock;
        if(verbose)printf("  Clock %lu: router %d sends REQUEST to router %d\n",*clock,u,v);
        if(m->r[v].rx_packets>=RX_BUFFER_PACKETS){
            m->r[v].busy_events++;m->r[u].choke_events++;
            if(verbose)printf("  Clock %lu: receiver buffer FULL; ACK withheld (BUSY/CHOKE)\n",*clock);
            /* Deterministic modeled wait until a receive slot is available. No concurrent
               traffic is simulated, so an already-full buffer cannot drain automatically. */
            puts("  Transfer blocked: receive buffer is full; communication attempt fails.");
            *latency=*clock-start;return 0;
        }
        ++*clock; /* ACK cycle */
        if(verbose)printf("  Clock %lu: router %d ACKs (receive buffer has space: %d/%d)\n",
                          *clock,v,m->r[v].rx_packets,RX_BUFFER_PACKETS);
        m->r[v].rx_packets++; /* reserve receive slot */
        for(int b=0;b<MAX_BITS;b++){
            ++*clock;
            if(verbose)printf("  Clock %lu: DATA bit[%02d]=%u (%d -> %d)\n",*clock,b,bits[b],u,v);
        }
        /* Complete packet is now received: store-and-forward release/reservation model. */
        m->r[v].rx_packets--;
        if(verbose)printf("  Clock %lu: all 16 bits received; packet stored at router %d\n",*clock,v);
    }
    *latency=*clock-start;
    return 1;
}
static void communicate(Mesh *m,int s,int d,const unsigned char bits[MAX_BITS],int verbose,
                        unsigned long *clock,Metrics *stats){
    int path[MAX_NODES];unsigned long latency=0;
    int hops=shortest_path(m,s,d,path,MAX_NODES);
    if(s==d){puts("Source equals destination: local delivery (0 hops).");latency=0;metrics_attempt(stats,0,1);return;}
    if(hops<0){printf("No route from %d to %d: failed routers disconnect this pair.\n",s,d);++*clock;latency=1;metrics_attempt(stats,latency,0);return;}
    printf("Path (%d hops): ",hops);show_path(path,hops);
    int ok=send_path(m,path,hops,bits,clock,verbose,&latency);
    metrics_attempt(stats,latency,ok);
    printf("Communication %s; latency = %lu cycles.\n",ok?"SUCCESS":"FAILED",latency);
}
int main(void){
    Mesh mesh;Metrics stats={0,0,0,0,0};unsigned long clock=0;
    puts("=== Adaptive Mesh NoC: 16-bit, Handshake, Store-and-Forward ===");
    int rows=ask("Mesh rows (1..32): ",1,MAX_DIM),cols=ask("Mesh columns (1..32): ",1,MAX_DIM);
    mesh_init(&mesh,rows,cols);
    printf("Reference parameters: send register=%d bits, flit=%d bits, TX/RX buffers=%d/%d packets, interim queue=%d flits\n",
           SEND_REGISTER_BITS, FLIT_BITS, TX_BUFFER_PACKETS, RX_BUFFER_PACKETS, INTERIM_QUEUE_FLITS);
    show_mesh(&mesh);
    int nf=ask("Number of failed routers (0..router count): ",0,mesh.count);
    for(int i=0;i<nf;i++){int n=ask("Failed router ID: ",0,mesh.count-1);if(mesh.r[n].failed){puts("Already failed; choose another.");i--;}else mesh_fail(&mesh,n);}
    show_mesh(&mesh);
    int running=1;
    while(running){
        puts("\n========= MENU =========");
        puts("1. Unicast");puts("2. Multicast");puts("3. Broadcast");
        puts("4. Display mesh");puts("5. Fail a router");puts("6. Restore a router");
        puts("7. Display latency statistics");puts("0. Exit");
        int choice=ask("Choice: ",0,7);if(choice==0)break;
        if(choice==4){show_mesh(&mesh);continue;}
        if(choice==5||choice==6){int n=ask("Router ID: ",0,mesh.count-1);if(choice==5)mesh_fail(&mesh,n);else mesh_restore(&mesh,n);continue;}
        if(choice==7){print_metrics(&stats);continue;}
        int s=ask("Source router ID: ",0,mesh.count-1);
        if(mesh.r[s].failed){puts("Source is failed.");continue;}
        unsigned char bits[MAX_BITS];get_16bit_data(bits);
        int verbose=ask("Show every bit and clock cycle? (1=yes, 0=no): ",0,1);
        if(choice==1){
            int d=ask("Destination router ID: ",0,mesh.count-1);
            if(mesh.r[d].failed){puts("Destination is failed.");++clock;metrics_attempt(&stats,1,0);continue;}
            communicate(&mesh,s,d,bits,verbose,&clock,&stats);
        }else if(choice==2){
            int n=ask("Number of multicast destinations: ",1,mesh.count-1),used=0,dests[MAX_NODES];
            for(int i=0;i<n;i++){int d=ask("Destination ID: ",0,mesh.count-1),dup=0;for(int j=0;j<used;j++)if(dests[j]==d)dup=1;
                if(d==s||mesh.r[d].failed||dup){puts("Invalid, failed, source, or duplicate destination; retry.");i--;continue;}dests[used++]=d;}
            for(int i=0;i<used;i++){printf("\nMULTICAST %d/%d\n",i+1,used);communicate(&mesh,s,dests[i],bits,verbose,&clock,&stats);}
        }else if(choice==3){
            puts("Broadcast: independent packet copy to every other active router.");
            for(int d=0;d<mesh.count;d++)if(d!=s&&!mesh.r[d].failed){printf("\nBROADCAST destination %d\n",d);communicate(&mesh,s,d,bits,verbose,&clock,&stats);}
        }
        print_metrics(&stats);
    }
    print_metrics(&stats);
    printf("Global simulated clock: %lu cycles\n",clock);
    puts("Model note: receive-buffer capacity is 4 packets. The single-packet baseline releases a slot after full reception.");
    return 0;
}
