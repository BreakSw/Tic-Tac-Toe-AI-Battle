#include <stdio.h>
#include <stdlib.h>
#include <rpc/rpc.h>
#include "ttt.h"

void print_board(CLIENT *cl) {
    char b[3][3];
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            int idx = i * 10 + j;
            int *c = ttt_get_cell_1(&idx, cl);
            b[i][j] = *c;
        }
    }
    printf("\n %c | %c | %c \n---+---+---\n %c | %c | %c \n---+---+---\n %c | %c | %c \n",
           b[0][0], b[0][1], b[0][2],
           b[1][0], b[1][1], b[1][2],
           b[2][0], b[2][1], b[2][2]);
}

int main(int argc, char **argv) {
    if (argc != 2) {
        fprintf(stderr, "usage: %s host\n", argv[0]);
        exit(1);
    }

    CLIENT *cl = clnt_create(argv[1], TTT_PROG, TTT_VERS, "tcp");
    if (!cl) {
        clnt_pcreateerror(argv[1]);
        exit(1);
    }

    ttt_init_1(NULL, cl);
    printf("=== 你(X) vs DeepSeek(O) ===\n");

    while (1) {
        print_board(cl);
        int x, y;
        printf("输入 x y（0-2）：");
        if (scanf("%d %d", &x, &y) != 2) break;

        int pos = x * 10 + y;
        int *r = ttt_move_1(&pos, cl);

        if (*r == -1) {
            printf("❌ 无效位置！\n");
            continue;
        }

        if (*r == 1) {
            print_board(cl);
            printf("🎉 你赢了！\n");
            break;
        }
        if (*r == 3) {
            print_board(cl);
            printf("🤝 平局！\n");
            break;
        }

        int *ai = ttt_ai_move_1(NULL, cl);
        if (*ai == 2) {
            print_board(cl);
            printf("🤖 DeepSeek 赢了！\n");
            break;
        }
        if (*ai == -2) {
            print_board(cl);
            printf("🤝 平局！\n");
            break;
        }
    }

    clnt_destroy(cl);
    return 0;
}