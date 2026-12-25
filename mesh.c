#include "mesh.h"
#include <string.h>
int mesh_init(Mesh *m,int rows,int cols) {
    if(!m||rows<1||cols<1||rows>MAX_DIM||cols>MAX_DIM)return 0;
    memset(m,0,sizeof(*m)); m->rows=rows;m->cols=cols;m->count=rows*cols;
    for(int r=0;r<rows;r++)for(int c=0;c<cols;c++){
        int id=r*cols+c;
        for(int p=0;p<PORTS;p++)m->r[id].neighbor[p]=-1;
        if(r>0)m->r[id].neighbor[NORTH]=(r-1)*cols+c;
        if(c+1<cols)m->r[id].neighbor[EAST]=r*cols+c+1;
        if(r+1<rows)m->r[id].neighbor[SOUTH]=(r+1)*cols+c;
        if(c>0)m->r[id].neighbor[WEST]=r*cols+c-1;
    } return 1;
}
int mesh_neighbor(const Mesh *m,int node,int port){
    if(!m||node<0||node>=m->count||port<0||port>=PORTS||m->r[node].failed)return -1;
    int v=m->r[node].neighbor[port];
    if(v<0||m->r[v].failed)return -1;
    return v;
}
int mesh_fail(Mesh *m,int node){if(!m||node<0||node>=m->count)return 0;m->r[node].failed=1;return 1;}
int mesh_restore(Mesh *m,int node){if(!m||node<0||node>=m->count)return 0;m->r[node].failed=0;return 1;}
const char *port_name(int p){static const char *n[]={"NORTH","EAST","SOUTH","WEST"};return p>=0&&p<4?n[p]:"INVALID";}
