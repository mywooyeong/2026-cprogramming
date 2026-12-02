/*
 * 오목 (19x19, 2인용, 자유룰: 5개 이상 연속이면 승리)
 *
 * 컴파일: gcc -o omok omok.c
 * 실행:   ./omok
 *
 * 입력: 좌표(열 문자 + 행 번호), 예) K10, d4
 *       u = 무르기, n = 새 게임, q = 종료
 *
 * 한글이 깨질 때 (CLion): Settings > Editor > General > Console 의
 *   Default Encoding 을 UTF-8 로 바꾸고, File Encodings 도 UTF-8 로 맞추세요.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef _WIN32
#include <windows.h>   /* 콘솔 한글 출력 설정용 (Windows에서만 사용) */
#endif

#define N 19

static int board[N][N];          /* 0: 빈칸, 1: 흑, 2: 백 */
static int mark[N][N];           /* 승리한 5개 이상의 줄 표시 */
static int hx[N * N], hy[N * N]; /* 수 기록 (무르기용) */
static int hn, turn, over;
static int score[3];

static void new_game(void)
{
    memset(board, 0, sizeof(board));
    memset(mark, 0, sizeof(mark));
    hn = 0;
    turn = 1;
    over = 0;
}

static void print_board(void)
{
    int x, y;

    printf("\n    ");
    for (x = 0; x < N; x++)
        printf(" %c ", 'A' + x);
    printf("\n");

    for (y = 0; y < N; y++) {
        printf("%3d ", y + 1);
        for (x = 0; x < N; x++) {
            int last = (hn > 0 && hx[hn - 1] == x && hy[hn - 1] == y);
            char c = board[y][x] == 1 ? 'X' : 'O';

            if (!board[y][x])
                printf(" . ");
            else if (mark[y][x])
                printf("(%c)", c);   /* 승리한 줄 */
            else if (last)
                printf("[%c]", c);   /* 마지막 수 */
            else
                printf(" %c ", c);
        }
        printf(" %d\n", y + 1);
    }

    printf("    ");
    for (x = 0; x < N; x++)
        printf(" %c ", 'A' + x);
    printf("\n\n");
    printf("흑(X) %d승  |  백(O) %d승\n", score[1], score[2]);
}

/* (x, y)에 둔 돌 기준으로 5개 이상 이어졌는지 검사하고, 이어졌다면 표시 */
static int check_win(int x, int y)
{
    static const int dx[4] = {1, 0, 1, 1};
    static const int dy[4] = {0, 1, 1, -1};
    int col = board[y][x];
    int d;

    for (d = 0; d < 4; d++) {
        int cnt = 1, s, i;

        for (s = -1; s <= 1; s += 2) {
            for (i = 1;; i++) {
                int nx = x + dx[d] * i * s;
                int ny = y + dy[d] * i * s;
                if (nx < 0 || ny < 0 || nx >= N || ny >= N ||
                    board[ny][nx] != col)
                    break;
                cnt++;
            }
        }

        if (cnt >= 5) {
            mark[y][x] = 1;
            for (s = -1; s <= 1; s += 2) {
                for (i = 1;; i++) {
                    int nx = x + dx[d] * i * s;
                    int ny = y + dy[d] * i * s;
                    if (nx < 0 || ny < 0 || nx >= N || ny >= N ||
                        board[ny][nx] != col)
                        break;
                    mark[ny][nx] = 1;
                }
            }
            return 1;
        }
    }
    return 0;
}

static void undo(void)
{
    int x, y, c;

    if (hn == 0) {
        printf("되돌릴 수가 없습니다.\n");
        return;
    }
    hn--;
    x = hx[hn];
    y = hy[hn];
    c = board[y][x];
    if (over) {                  /* 승리 직후라면 승수도 되돌림 */
        score[c]--;
        memset(mark, 0, sizeof(mark));
        over = 0;
    }
    board[y][x] = 0;
    turn = c;
}

int main(void)
{
    char line[128];

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);   /* Windows 콘솔에서 한글이 깨지지 않도록 UTF-8 출력 */
#endif

    new_game();

    for (;;) {
        char *p;

        print_board();

        if (over) {
            if (hn == N * N)
                printf("무승부입니다!\n");
            else
                printf("%s 승리!\n", turn == 1 ? "흑(X)" : "백(O)");
            printf("명령 (n: 새 게임, u: 무르기, q: 종료) > ");
        } else {
            printf("%s 차례. 좌표 입력 (예: K10, u: 무르기, n: 새 게임, q: 종료) > ",
                   turn == 1 ? "흑(X)" : "백(O)");
        }

        if (!fgets(line, sizeof(line), stdin))
            break;

        p = line;
        while (*p == ' ' || *p == '\t')
            p++;

        if (isalpha((unsigned char)p[0]) && isdigit((unsigned char)p[1])) {
            int x, y;

            if (over) {
                printf("게임이 끝났습니다. n으로 새 게임을 시작하세요.\n");
                continue;
            }
            x = toupper((unsigned char)p[0]) - 'A';
            y = atoi(p + 1) - 1;
            if (x < 0 || x >= N || y < 0 || y >= N) {
                printf("판 밖입니다. A~S, 1~19 범위로 입력하세요.\n");
                continue;
            }
            if (board[y][x]) {
                printf("이미 돌이 있는 자리입니다.\n");
                continue;
            }

            board[y][x] = turn;
            hx[hn] = x;
            hy[hn] = y;
            hn++;

            if (check_win(x, y)) {
                over = 1;
                score[turn]++;
            } else if (hn == N * N) {
                over = 1;
            } else {
                turn = (turn == 1) ? 2 : 1;
            }
        } else if (tolower((unsigned char)p[0]) == 'u') {
            undo();
        } else if (tolower((unsigned char)p[0]) == 'n') {
            new_game();
        } else if (tolower((unsigned char)p[0]) == 'q') {
            break;
        } else {
            printf("알 수 없는 입력입니다.\n");
        }
    }

    printf("게임을 종료합니다.\n");
    return 0;
}
