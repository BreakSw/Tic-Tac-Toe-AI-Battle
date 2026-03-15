#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <curl/curl.h>
#include "ttt.h"
#include "config.h"

static char board[3][3];
static const char PLAYER = 'X';
static const char AI = 'O';

struct Memory { char *buf; size_t len; };

static size_t write_cb(void *data, size_t sz, size_t n, struct Memory *m) {
    size_t total = sz * n;
    char *temp = realloc(m->buf, m->len + total + 1);
    temp[m->len + total] = 0;
    memcpy(temp + m->len, data, total);
    m->buf = temp;
    m->len += total;
    return total;
}

void init_board() { for (int i=0;i<3;i++) for (int j=0;j<3;j++) board[i][j]=' '; }
int check_win(char c) {
    for(int i=0;i<3;i++) if(board[i][0]==c&&board[i][1]==c&&board[i][2]==c)return 1;
    for(int j=0;j<3;j++) if(board[0][j]==c&&board[1][j]==c&&board[2][j]==c)return 1;
    if(board[0][0]==c&&board[1][1]==c&&board[2][2]==c)return 1;
    if(board[0][2]==c&&board[1][1]==c&&board[2][0]==c)return 1;
    return 0;
}
int is_full() { for(int i=0;i<3;i++)for(int j=0;j<3;j++)if(board[i][j]==' ')return 0;return 1;}

int find_win(char p) {
    for(int i=0;i<3;i++)for(int j=0;j<3;j++){
        if(board[i][j]==' '){
            board[i][j]=p;
            int w=check_win(p);
            board[i][j]=' ';
            if(w)return i*10+j;
        }
    }
    return -1;
}

int random_ai() {
    int w = find_win(AI); if(w!=-1)return w;
    int d = find_win(PLAYER); if(d!=-1)return d;
    if(board[1][1]==' ')return 11;
    int corners[]={00,02,20,22};
    for(int i=0;i<4;i++){int x=corners[i]/10,y=corners[i]%10;if(board[x][y]==' ')return corners[i];}
    for(int i=0;i<3;i++)for(int j=0;j<3;j++)if(board[i][j]==' ')return i*10+j;
    return -1;
}

int deepseek_ai() {
    CURL *curl = curl_easy_init();
    if(!curl)return -1;
    struct Memory m={0};
    m.buf=malloc(1);
    m.len=0;

    char prompt[2048];
    snprintf(prompt,sizeof(prompt),
"你是顶级井字棋AI，执O。\n"
"棋盘：\n"
"行0：[%c,%c,%c]\n"
"行1：[%c,%c,%c]\n"
"行2：[%c,%c,%c]\n"
"规则：\n"
"1. 能一步赢就下\n"
"2. 对手要赢必须堵\n"
"3. 优先占中心、角\n"
"4. 只输出x y，不要任何文字",
    board[0][0],board[0][1],board[0][2],
    board[1][0],board[1][1],board[1][2],
    board[2][0],board[2][1],board[2][2]);

    char json[2048];
    snprintf(json,sizeof(json),
"{\"model\":\"deepseek-chat\",\"messages\":[{\"role\":\"user\",\"content\":\"%s\"}]}",prompt);

    struct curl_slist *headers=NULL;
    char auth[512];
    snprintf(auth,sizeof(auth),"Authorization: Bearer %s",DEEPSEEK_API_KEY);
    headers=curl_slist_append(headers,"Content-Type: application/json");
    headers=curl_slist_append(headers,auth);

    curl_easy_setopt(curl,CURLOPT_URL,DEEPSEEK_API_URL);
    curl_easy_setopt(curl,CURLOPT_POSTFIELDS,json);
    curl_easy_setopt(curl,CURLOPT_HTTPHEADER,headers);
    curl_easy_setopt(curl,CURLOPT_WRITEFUNCTION,write_cb);
    curl_easy_setopt(curl,CURLOPT_WRITEDATA,&m);

    CURLcode res=curl_easy_perform(curl);
    if(res!=CURLE_OK){free(m.buf);curl_easy_cleanup(curl);return -1;}

    int x=0,y=0;
    sscanf(m.buf,"%d %d",&x,&y);
    free(m.buf);
    curl_easy_cleanup(curl);
    return x*10+y;
}

int *ttt_init_1_svc(void *argp, struct svc_req *rqstp){static int r;init_board();r=0;return &r;}
int *ttt_get_cell_1_svc(int *idx, struct svc_req *rqstp){static int r;r=board[*idx/10][*idx%10];return &r;}

int *ttt_move_1_svc(int *pos, struct svc_req *rqstp){
    static int r;r=-1;
    int x=*pos/10,y=*pos%10;
    if(x<0||x>=3||y<0||y>=3||board[x][y]!=' ')return &r;
    board[x][y]=PLAYER;
    if(check_win(PLAYER)){r=1;return &r;}
    if(is_full()){r=3;return &r;}
    r=0;return &r;
}

int *ttt_ai_move_1_svc(void *argp, struct svc_req *rqstp){
    static int r;r=-1;
    int pos=deepseek_ai();
    int x=pos/10,y=pos%10;

    if(x<0||x>=3||y<0||y>=3||board[x][y]!=' ')pos=random_ai();
    x=pos/10;y=pos%10;

    if(x>=0&&x<3&&y>=0&&y<3&&board[x][y]==' '){
        board[x][y]=AI;
        if(check_win(AI)){r=2;return &r;}
        if(is_full()){r=-2;return &r;}
        r=0;
    }
    return &r;
}