#include <stdio.h>
#include <limits.h>
#include <float.h>

#define R 5
#define C 5
#define N (R * C)
#define ENTRY_R 0
#define ENTRY_C 2
#define INF 9999
#define M 3

#define RED     "\x1b[31m"
#define GRN     "\x1b[32m"
#define YEL     "\x1b[33m"
#define BLU     "\x1b[34m"
#define MAG     "\x1b[35m"
#define CYN     "\x1b[36m"
#define WHT     "\x1b[37m"
#define BOLD    "\x1b[1m"
#define RESET   "\x1b[0m"

typedef struct { int r, c; } Pos;
typedef struct { int type, id, cap, occ, color, dist; } Cell;
typedef struct { Cell g[R][C]; int total; } Lot;

int dr[4] = {-1, 1, 0, 0};
int dc[4] = {0, 0, -1, 1};

int valid(int r, int c){ return r >= 0 && c >= 0 && r < R && c < C; }

void init(Lot *p) {
    int layout[R][C] = {
        {0,0,0,0,0}, {1,1,0,1,1}, {0,0,0,0,0}, {1,1,0,1,1}, {0,0,0,0,0}
    };
    int id = 1; p->total = 0;
    for(int i=0;i<R;i++)for(int j=0;j<C;j++){
        Cell *c=&p->g[i][j];
        c->type=layout[i][j]; c->occ=0; c->color=0; c->dist=INF;
        if(c->type){ c->id=id++; c->cap=6+(c->id%2); p->total++; }
    }
    p->g[1][1].occ = 1; p->g[3][3].occ = 1;
}

void bellman(Lot *p){
    for(int i=0;i<R;i++)for(int j=0;j<C;j++) p->g[i][j].dist=INF;
    p->g[ENTRY_R][ENTRY_C].dist=0;

    for(int k=0;k<N-1;k++)
        for(int i=0;i<R;i++)for(int j=0;j<C;j++){
            if(p->g[i][j].dist == INF) continue;
            for(int d=0;d<4;d++){
                int nr=i+dr[d], nc=j+dc[d];
                if(valid(nr,nc) && p->g[nr][nc].dist > p->g[i][j].dist+1)
                    p->g[nr][nc].dist = p->g[i][j].dist + 1;
            }
        }
}

int safe_color(Lot *p, int r, int c, int color){
    for(int d=0; d<4; d++){
        int nr=r+dr[d], nc=c+dc[d];
        if(valid(nr,nc) && p->g[nr][nc].type && p->g[nr][nc].color == color)
            return 0;
    }
    return 1;
}

int color_cells(Lot *p, int idx){
    if(idx >= N) return 1;
    int r=idx/C, c=idx%C;
    if(!p->g[r][c].type) return color_cells(p,idx+1);
    for(int col=1; col<=M; col++){
        if(safe_color(p,r,c,col)){
            p->g[r][c].color=col;
            if(color_cells(p,idx+1)) return 1;
            p->g[r][c].color=0;
        }
    }
    return 0;
}

void color_slots(Lot *p){ color_cells(p,0); }

double calc_fee(int dist, int waste){
    double base=5.0, dist_penalty=0.5, waste_bonus=0.2;
    if(dist <= 0) dist=1;
    double fee = base + dist*dist_penalty - waste*waste_bonus;
    return (fee < 1.0)?1.0:fee;
}

Pos best_slot(Lot *p,int size){
    bellman(p);
    double best=-DBL_MAX; Pos ans={-1,-1};

    for(int i=0;i<R;i++)for(int j=0;j<C;j++){
        Cell *c=&p->g[i][j];
        if(c->type && !c->occ && c->cap >= size){
            int waste=c->cap-size;
            if(c->dist==INF) continue;
            double profit=0.6/(double)c->dist + 0.4/(double)(waste+1);
            if(profit > best){ best=profit; ans=(Pos){i,j}; }
        }
    }
    return ans;
}

void show(Lot *p, Pos mark) {
    printf("\n%s%s\tSMART PARKING LOT STATUS%s\n", BOLD, CYN, RESET);
    printf("%s------------------------------------------------------------%s\n", CYN, RESET);

    printf("      ");
    for (int j = 0; j < C; j++)
        printf(" %2d    ", j);
    printf("\n");

    for (int i = 0; i < R; i++) {
        printf("%sR%-2d  %s", WHT, i, RESET);
        for (int j = 0; j < C; j++) {
            Cell *c = &p->g[i][j];

            if (i == ENTRY_R && j == ENTRY_C)
                printf("%s  In   %s", BLU, RESET);
            else if (!c->type)
                printf("%s  ..   %s", CYN, RESET);
            else {
                const char *clr = (i == mark.r && j == mark.c) ? YEL :
                                  c->occ ? RED :
                                  (c->color == 1 ? GRN :
                                   c->color == 2 ? BLU : MAG);

                printf("%s  %c%02d  %s", clr, c->occ ? 'F' : 'E', c->id, RESET);
            }
        }
        printf("\n");
    }

    printf("%s------------------------------------------------------------%s\n", CYN, RESET);
    printf("%sE = Empty  F = Filled  In = Entry point%s\n", WHT, RESET);
}

int main(){
    Lot lot; init(&lot); color_slots(&lot);
    int ch,size,id,car=1; Pos p;

    printf("\n%s%s  SMART PARKING SYSTEM  %s\n", BOLD, CYN, RESET);
    show(&lot,(Pos){-1,-1});

    while(1){
        printf("\n%sOptions:%s\n", BOLD, RESET);
        printf("%s[1]%s Park a car\n", GRN, RESET);
        printf("%s[2]%s Unpark a car\n", YEL, RESET);
        printf("%s[0]%s Exit\n", RED, RESET);
        printf("%sEnter choice:%s ", CYN, RESET);

        if(scanf("%d",&ch)!=1){ while(getchar()!='\n'); continue; }
        if(ch==0) break;

        if(ch==1){
            printf("%sEnter Car %d size (1 to 10): %s", YEL, car, RESET);
            if(scanf("%d",&size)!=1){ while(getchar()!='\n'); continue; }

            p=best_slot(&lot,size);
            if(p.r!=-1){
                Cell *c=&lot.g[p.r][p.c];
                c->occ=1;
                double fee=calc_fee(c->dist,c->cap-size);
                printf("%s Slot:%d (Capacity:%d Distance:%d) Fee:Rs %.2f%s\n",
                        GRN,c->id,c->cap,c->dist,fee,RESET);
                show(&lot,p); car++;

            } else printf("%s No suitable slot available.%s\n", RED, RESET);
        }
        else if(ch==2){
            printf("%sEnter Slot ID to unpark:%s ", YEL, RESET);
            if(scanf("%d",&id)!=1){ while(getchar()!='\n'); continue; }
            int found=0; Pos up={-1,-1};

            for(int i=0;i<R;i++)for(int j=0;j<C;j++){
                Cell *c=&lot.g[i][j];
                if(c->type && c->id==id && c->occ){
                    c->occ=0; found=1; up=(Pos){i,j};
                }
            }

            if(found){
                printf("%s Slot #%d is now free!%s\n", GRN, id, RESET);
                show(&lot,up);
            } else printf("%s Invalid ID or already empty.%s\n", RED, RESET);
        }
    }
    printf("%s\nExiting...%s\n", CYN, RESET);
    return 0;
}
