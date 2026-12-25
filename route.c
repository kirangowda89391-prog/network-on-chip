#include "route.h"
static int dist[MAX_NODES];
int shortest_path(Mesh *m,int s,int d,int *path,int cap){
    int q[MAX_NODES],h=0,t=0;
    if(!m||s<0||d<0||s>=m->count||d>=m->count||m->r[s].failed||m->r[d].failed)return -1;
    for(int i=0;i<m->count;i++)dist[i]=-1;
    dist[s]=0;q[t++]=s;
    while(h<t){int u=q[h++];for(int p=0;p<PORTS;p++){int v=mesh_neighbor(m,u,p);if(v>=0&&dist[v]<0){dist[v]=dist[u]+1;q[t++]=v;}}}
    if(dist[d]<0)return -1;
    if(path){
        if(dist[d]+1>cap)return -1;
        int rev[MAX_NODES],n=0,cur=d;rev[n++]=cur;
        while(cur!=s){int prev=-1;for(int p=0;p<PORTS;p++){int v=mesh_neighbor(m,cur,(p+2)%4);if(v>=0&&dist[v]==dist[cur]-1){prev=v;break;}}
            if(prev<0) return -1;
            cur=prev;
            rev[n++]=cur;
        }
        for(int i=0;i<n;i++)path[i]=rev[n-1-i];
    }return dist[d];
}
