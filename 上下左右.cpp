#include <iostream>
#include <conio.h>
#include <cstring>
#include <cstdlib>
#include <string>
#include <vector>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <ctime>
#include <cmath>
#include <iomanip>
#include <windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

using namespace std;

const int VIEW_W = 59;
const int VIEW_H = 25;
const int HALF_W = VIEW_W / 2;
const int HALF_H = VIEW_H / 2;

const int MAP = 20001;
const int OFFSET = MAP / 2;

const double PI = 3.14159265358979323846;

vector<unsigned char> board;
inline int idx(int x, int y) { return x * MAP + y; }

const int BLOCK = 64;
const int BLOCK_SHIFT = 6;
const int BLOCKS_PER_SIDE = (MAP + BLOCK - 1) / BLOCK;
vector<int> blockCount;

void setCellTracked(int x, int y, unsigned char v) {
    if (x < 0 || x >= MAP || y < 0 || y >= MAP) return;
    int bx = x >> BLOCK_SHIFT;
    int by = y >> BLOCK_SHIFT;
    int key = bx * BLOCKS_PER_SIDE + by;
    unsigned char old = board[idx(x, y)];
    if (old == 0 && v != 0) blockCount[key]++;
    else if (old != 0 && v == 0) blockCount[key]--;
    board[idx(x, y)] = v;
}

void clearBoardTracked() {
    for (int bx = 0; bx < BLOCKS_PER_SIDE; bx++) {
        for (int by = 0; by < BLOCKS_PER_SIDE; by++) {
            int key = bx * BLOCKS_PER_SIDE + by;
            if (blockCount[key] == 0) continue;
            int x0 = bx << BLOCK_SHIFT;
            int y0 = by << BLOCK_SHIFT;
            for (int i = x0; i < x0 + BLOCK && i < MAP; i++)
                for (int j = y0; j < y0 + BLOCK && j < MAP; j++)
                    board[idx(i, j)] = 0;
            blockCount[key] = 0;
        }
    }
}

struct InitCell { int x, y; unsigned char v; };
vector<InitCell> initPattern;

// ===== 时间旅行快照 =====
struct Snapshot {
    long long step;
    int px, py, dir, state;
    vector<InitCell> cells;
};
const int MAX_SNAPSHOTS = 8;
const long long SNAPSHOT_INTERVAL = 10000000LL;
const size_t MAX_SNAPSHOT_CELLS = 5000000ULL;
vector<Snapshot> snapshots;
long long lastSnapshotStep = 0;

void clearSnapshots() {
    snapshots.clear();
    lastSnapshotStep = 0;
}

void takeSnapshot(long long step, int px, int py, int dir, int st) {
    Snapshot s;
    s.step = step; s.px = px; s.py = py; s.dir = dir; s.state = st;
    for (int bx = 0; bx < BLOCKS_PER_SIDE; bx++) {
        for (int by = 0; by < BLOCKS_PER_SIDE; by++) {
            int key = bx * BLOCKS_PER_SIDE + by;
            if (blockCount[key] == 0) continue;
            int x0 = bx << BLOCK_SHIFT;
            int y0 = by << BLOCK_SHIFT;
            for (int i = x0; i < x0 + BLOCK && i < MAP; i++)
                for (int j = y0; j < y0 + BLOCK && j < MAP; j++) {
                    unsigned char v = board[idx(i, j)];
                    if (v) {
                        if (s.cells.size() >= MAX_SNAPSHOT_CELLS) {
                            lastSnapshotStep = step;
                            return;
                        }
                        s.cells.push_back({i, j, v});
                    }
                }
        }
    }
    if ((int)snapshots.size() >= MAX_SNAPSHOTS) snapshots.erase(snapshots.begin());
    snapshots.push_back(s);
    lastSnapshotStep = step;
}

void restoreSnapshot(const Snapshot& s, int &px, int &py, int &dir, int &st) {
    clearBoardTracked();
    for (auto &c : s.cells) setCellTracked(c.x, c.y, c.v);
    px = s.px; py = s.py; dir = s.dir; st = s.state;
}

int findSnapshot(long long target) {
    int best = -1;
    long long bestStep = -1;
    for (int i = 0; i < (int)snapshots.size(); i++) {
        if (snapshots[i].step <= target && snapshots[i].step > bestStep) {
            best = i;
            bestStep = snapshots[i].step;
        }
    }
    return best;
}

const int COLOR_DEFAULT = 7;
const int COLOR_0 = 8, COLOR_1 = 10, COLOR_2 = 14, COLOR_3 = 12;
const int COLOR_4 = 9, COLOR_5 = 13, COLOR_6 = 11, COLOR_7 = 15;
const int COLOR_8 = 6, COLOR_9 = 5, COLOR_ARROW = 15;

HANDLE hConsole;

const int MAX_K = 10;
const int MAX_C = 10;
int K = 2, C = 2;
int turnTable[MAX_K][MAX_C];
int writeTable[MAX_K][MAX_C];
int nextState[MAX_K][MAX_C];
int state = 0, initialState = 0;

void setColor(int color) { SetConsoleTextAttribute(hConsole, color); }
void hideCursor() {
    CONSOLE_CURSOR_INFO ci;
    GetConsoleCursorInfo(hConsole, &ci);
    ci.bVisible = FALSE;
    SetConsoleCursorInfo(hConsole, &ci);
}
void gotoxy(int x, int y) {
    COORD pos = { (SHORT)x, (SHORT)y };
    SetConsoleCursorPosition(hConsole, pos);
}

int dx[4] = {-1, 0, 1, 0};
int dy[4] = {0, 1, 0, -1};

void resetTurnTable() {
    K = 2; C = 2;
    for (int s = 0; s < MAX_K; s++)
        for (int c = 0; c < MAX_C; c++) {
            turnTable[s][c] = 0; writeTable[s][c] = 0; nextState[s][c] = 0;
        }
    turnTable[0][0] = 3; writeTable[0][0] = 1; nextState[0][0] = 1;
    turnTable[0][1] = 3; writeTable[0][1] = 1; nextState[0][1] = 1;
    turnTable[1][0] = 1; writeTable[1][0] = 1; nextState[1][0] = 1;
    turnTable[1][1] = 0; writeTable[1][1] = 0; nextState[1][1] = 0;
    state = 0; initialState = 0;
}

void presetFibonacci() { resetTurnTable(); }

void preset10Color() {
    K = 1; C = 10;
    for (int s = 0; s < MAX_K; s++)
        for (int c = 0; c < MAX_C; c++) {
            turnTable[s][c] = 0; writeTable[s][c] = 0; nextState[s][c] = 0;
        }
    for (int c = 0; c < 8; c++) {
        turnTable[0][c] = 2; writeTable[0][c] = (c + 1) % C; nextState[0][c] = 0;
    }
    turnTable[0][8] = 3; writeTable[0][8] = 9; nextState[0][8] = 0;
    turnTable[0][9] = 1; writeTable[0][9] = 0; nextState[0][9] = 0;
    state = 0; initialState = 0;
}

const char* turnName(int t) {
    switch (t) { case 0: return "直行"; case 1: return "右转"; case 2: return "掉头"; case 3: return "左转"; }
    return "?";
}
const char* turnShort(int t) {
    switch (t) { case 0: return "直"; case 1: return "右"; case 2: return "掉"; case 3: return "左"; }
    return "?";
}
void applyTurn(int &dir, int t) {
    if (t == 1) dir = (dir + 1) % 4;
    else if (t == 3) dir = (dir + 3) % 4;
    else if (t == 2) dir = (dir + 2) % 4;
}
const char* arrow(int dir) {
    switch (dir) { case 0: return "^"; case 1: return ">"; case 2: return "v"; case 3: return "<"; }
    return "?";
}

int winX = OFFSET - HALF_H;
int winY = OFFSET - HALF_W;
const int BLANK_LEN = 110;

int colorOf(int v) {
    switch (v) {
        case 0: return COLOR_0; case 1: return COLOR_1; case 2: return COLOR_2;
        case 3: return COLOR_3; case 4: return COLOR_4; case 5: return COLOR_5;
        case 6: return COLOR_6; case 7: return COLOR_7; case 8: return COLOR_8;
        case 9: return COLOR_9;
    }
    return COLOR_DEFAULT;
}

void drawStatus(int px, int py, int delay, long long stepCount) {
    string blank(BLANK_LEN, ' ');
    gotoxy(0, VIEW_H + 1);
    setColor(COLOR_DEFAULT);
    cout << blank << '\n' << blank << '\n' << blank << '\n' << blank << '\n';
    gotoxy(0, VIEW_H + 1);
    int x = py - OFFSET, y = OFFSET - px;
    cout << "坐标(" << x << "," << y << ")"
         << "  步数:" << stepCount
         << "  速度:" << delay << "ms"
         << "  K:" << K << " C:" << C
         << "  状态:" << state
         << "  快照:" << snapshots.size();
    if (snapshots.size() >= 2) {
        long long span = snapshots.back().step - snapshots.front().step;
        cout << " (快照区间 " << span << " 步)";
    } else if (snapshots.size() == 1) {
        cout << " (1 个锚点)";
    }
    cout << "\n";
    cout << "s开始 | p暂停 | +/-调速 | a~i 快进 | j跳步 | "
         << "t规则 | l快捷 | o初始 | m重置 | z存档 | x读档 | ESC退出\n";
    cout << "规则: ";
    if (K * C <= 6) {
        for (int s = 0; s < K; s++)
            for (int c = 0; c < C; c++)
                cout << "S" << s << "C" << c << ":" << turnShort(turnTable[s][c])
                     << writeTable[s][c] << "→S" << nextState[s][c] << " ";
    } else {
        for (int c = 0; c < C; c++)
            cout << c << ":" << turnShort(turnTable[state][c])
                 << writeTable[state][c] << "→" << nextState[state][c] << " ";
    }
    cout << "          \n";
    cout.flush();
}

void drawFull(int px, int py, int dir, int delay, long long stepCount) {
    gotoxy(0, 0);
    for (int i = 0; i < VIEW_H; i++) {
        for (int j = 0; j < VIEW_W; j++) {
            int mx = winX + i, my = winY + j;
            if (mx == px && my == py) { setColor(COLOR_ARROW); cout << arrow(dir); }
            else if (mx >= 0 && mx < MAP && my >= 0 && my < MAP) {
                int v = board[idx(mx, my)];
                setColor(colorOf(v)); cout << v;
            } else { setColor(COLOR_DEFAULT); cout << ' '; }
        }
        cout << '\n';
    }
    drawStatus(px, py, delay, stepCount);
}

void drawCellAt(int mx, int my, int px, int py, int dir) {
    int row = mx - winX, col = my - winY;
    if (row < 0 || row >= VIEW_H || col < 0 || col >= VIEW_W) return;
    gotoxy(col, row);
    if (mx == px && my == py) { setColor(COLOR_ARROW); cout << arrow(dir); }
    else if (mx >= 0 && mx < MAP && my >= 0 && my < MAP) {
        int v = board[idx(mx, my)];
        setColor(colorOf(v)); cout << v;
    } else { setColor(COLOR_DEFAULT); cout << ' '; }
    setColor(COLOR_DEFAULT);
    cout.flush();
}

inline bool stepFast(int &px, int &py, int &dir) {
    if (px < 0 || px >= MAP || py < 0 || py >= MAP) return false;
    int c = board[idx(px, py)];
    int nd = dir;
    applyTurn(nd, turnTable[state][c]);
    int nx = px + dx[nd], ny = py + dy[nd];
    if (nx < 0 || nx >= MAP || ny < 0 || ny >= MAP) return false;
    dir = nd;
    setCellTracked(px, py, (unsigned char)writeTable[state][c]);
    state = nextState[state][c];
    px = nx; py = ny;
    return true;
}

bool stepSafe(int &px, int &py, int &dir) { return stepFast(px, py, dir); }

void clearProgressLine() {
    string blank(BLANK_LEN, ' ');
    for (int r = VIEW_H + 2; r <= VIEW_H + 8; r++) { gotoxy(0, r); cout << blank << flush; }
}

// ===== 棋盘分析 =====
struct BoardStats {
    long long nonZero;
    int colorCount;
    double Hn;
    double Hang;
    double radialCV;
    long long perimeter;
    long long maxDist;
    bool valid;
};

BoardStats analyzeBoard(int C_) {
    BoardStats st;
    st.nonZero = 0;
    st.perimeter = 0;
    st.maxDist = 0;
    st.colorCount = 0;
    st.Hn = 0;
    st.Hang = 0;
    st.radialCV = 0;
    st.valid = false;

    long long cnt[10] = {0};
    long long sector[16] = {0};
    static vector<long long> ring(20001, 0);
    fill(ring.begin(), ring.end(), 0);

    for (int bx = 0; bx < BLOCKS_PER_SIDE; bx++) {
        for (int by = 0; by < BLOCKS_PER_SIDE; by++) {
            int key = bx * BLOCKS_PER_SIDE + by;
            if (blockCount[key] == 0) continue;
            int x0 = bx << BLOCK_SHIFT;
            int y0 = by << BLOCK_SHIFT;
            for (int i = x0; i < x0 + BLOCK && i < MAP; i++) {
                for (int j = y0; j < y0 + BLOCK && j < MAP; j++) {
                    unsigned char v = board[idx(i, j)];
                    if (!v) continue;
                    st.nonZero++;
                    if (v < 10) cnt[v]++;

                    int dxi = j - OFFSET;
                    int dyi = i - OFFSET;

                    double ang = atan2((double)dyi, (double)dxi) + PI;
                    int sec = (int)(ang / (2.0 * PI / 16.0));
                    if (sec < 0) sec = 0;
                    if (sec >= 16) sec = 15;
                    sector[sec]++;

                    // 欧氏距离（与 atan2 坐标系一致）
                    int d = (int)(sqrt((double)dxi * dxi + (double)dyi * dyi) + 0.5);
                    if (d <= 20000) ring[d]++;
                    if (d > st.maxDist) st.maxDist = d;

                    bool border = false;
                    if (i - 1 < 0 || board[idx(i - 1, j)] == 0) border = true;
                    else if (i + 1 >= MAP || board[idx(i + 1, j)] == 0) border = true;
                    else if (j - 1 < 0 || board[idx(i, j - 1)] == 0) border = true;
                    else if (j + 1 >= MAP || board[idx(i, j + 1)] == 0) border = true;
                    if (border) st.perimeter++;
                }
            }
        }
    }

    for (int v = 0; v < C_ && v < 10; v++) if (cnt[v] > 0) st.colorCount++;

    if (st.nonZero > 0 && C_ > 1) {
        double H = 0;
        for (int v = 0; v < C_ && v < 10; v++) {
            if (cnt[v] == 0) continue;
            double p = (double)cnt[v] / st.nonZero;
            H -= p * log(p);
        }
        st.Hn = H / log((double)C_);
        if (st.Hn < 0) st.Hn = 0;
        if (st.Hn > 1) st.Hn = 1;
    }

    long long secTotal = 0;
    for (int s = 0; s < 16; s++) secTotal += sector[s];
    if (secTotal > 0) {
        double H = 0;
        for (int s = 0; s < 16; s++) {
            if (sector[s] == 0) continue;
            double p = (double)sector[s] / secTotal;
            H -= p * log(p);
        }
        st.Hang = H / log(16.0);
        if (st.Hang < 0) st.Hang = 0;
        if (st.Hang > 1) st.Hang = 1;
    }

    // 径向集中度：加权平均半径的标准差 / 均值
    long long ringTotal = 0;
    double sumR = 0, sumR2 = 0;
    for (int d = 0; d <= st.maxDist && d <= 20000; d++) {
        if (ring[d] > 0) {
            sumR += (double)d * ring[d];
            sumR2 += (double)d * d * ring[d];
            ringTotal += ring[d];
        }
    }
    if (ringTotal > 0) {
        double meanR = sumR / ringTotal;
        double varR = sumR2 / ringTotal - meanR * meanR;
        if (varR < 0) varR = 0;
        st.radialCV = (meanR > 0) ? (sqrt(varR) / meanR) : 0;
    }

    st.valid = (st.nonZero > 0);
    return st;
}

double scoreOf(char style, const BoardStats& s, int C_) {
    if (!s.valid) return 0;
    if (C_ <= 0) return 0;

    long long minN = (style == 'A') ? 5000 : 500;
    if (s.nonZero < minN) return 0;

    if (style == 'A' && s.colorCount < 2) return 0;

    double util = (double)s.colorCount / C_;
    double sqrtN = sqrt((double)s.nonZero);
    double radialScore = 1.0 / (1.0 + s.radialCV);
    double complexity = (double)s.perimeter / sqrt((double)s.nonZero + 1.0);

    if (style == 'A') {
        double scale = min(1.0, s.nonZero / 10000.0);
        return s.nonZero * util * (0.5 + 0.5 * s.Hn) * scale;
    } else if (style == 'B') {
        double scale = min(1.0, s.nonZero / 3000.0);
        return sqrtN * s.Hang * radialScore * (0.5 + 0.5 * s.Hn) * scale;
    } else if (style == 'C') {
        double scale = min(1.0, s.nonZero / 5000.0);
        return sqrtN * complexity * (0.5 + 0.5 * s.Hn) * scale;
    } else {
        double nA = min(1.0, s.nonZero / 50000.0);
        double nB = s.Hang * radialScore;
        double nC = min(1.0, complexity / 8.0);
        double scale = min(1.0, s.nonZero / 5000.0);
        return (0.25 * nA + 0.25 * nB + 0.25 * nC + 0.25 * s.Hn) * sqrtN * scale;
    }
}

// ===== 随机规则搜索 =====
void randomRuleSearch(char style) {
    int bakK = K, bakC = C;
    int bakTurn[MAX_K][MAX_C], bakWrite[MAX_K][MAX_C], bakNext[MAX_K][MAX_C];
    memcpy(bakTurn, turnTable, sizeof(turnTable));
    memcpy(bakWrite, writeTable, sizeof(writeTable));
    memcpy(bakNext, nextState, sizeof(nextState));
    int bakInitState = initialState;
    auto bakInit = initPattern;

    const int NUM_TRIALS = 30;
    const long long STEPS_PER_TRIAL = 200000;
    const DWORD TIME_LIMIT_MS = 15000;
    DWORD startTick = GetTickCount();

    double bestScore = -1;
    int bestK = 0, bestC = 0;
    int bestTurn[MAX_K][MAX_C], bestWrite[MAX_K][MAX_C], bestNext[MAX_K][MAX_C];
    memset(bestTurn, 0, sizeof(bestTurn));
    memset(bestWrite, 0, sizeof(bestWrite));
    memset(bestNext, 0, sizeof(bestNext));
    BoardStats bestStats;
    bestStats.valid = false;
    bool cancelled = false;
    bool timedOut = false;
    int doneTrials = 0;

    const char* styleName =
        (style == 'A') ? "密集多色" :
        (style == 'B') ? "花形" :
        (style == 'C') ? "迷宫" : "综合";

    for (int t = 0; t < NUM_TRIALS && !cancelled; t++) {
        if (GetTickCount() - startTick > TIME_LIMIT_MS) { timedOut = true; break; }

        int rK = 1 + rand() % 4, rC = 2 + rand() % 8;
        for (int s = 0; s < MAX_K; s++)
            for (int c = 0; c < MAX_C; c++) {
                turnTable[s][c] = 0; writeTable[s][c] = 0; nextState[s][c] = 0;
            }
        for (int s = 0; s < rK; s++)
            for (int c = 0; c < rC; c++) {
                turnTable[s][c] = rand() % 4;
                writeTable[s][c] = rand() % rC;
                nextState[s][c] = rand() % rK;
            }
        K = rK; C = rC; state = 0; initialState = 0;
        clearBoardTracked();
        int tx = OFFSET, ty = OFFSET, tdir = 0;
        for (long long k = 0; k < STEPS_PER_TRIAL; k++) {
            if (!stepFast(tx, ty, tdir)) break;
            if ((k & 0x3FFF) == 0 && _kbhit()) {
                int c = _getch();
                if (c == 27) { cancelled = true; break; }
            }
        }
        if (cancelled) break;

        BoardStats st = analyzeBoard(rC);
        double score = scoreOf(style, st, rC);
        doneTrials++;

        gotoxy(0, VIEW_H + 5);
        cout << "搜索[" << styleName << "] " << (t + 1) << "/" << NUM_TRIALS
             << "  K=" << rK << " C=" << rC
             << "  非零=" << st.nonZero
             << "  分=" << (long long)score
             << "  最佳=" << (long long)(bestScore > 0 ? bestScore : 0)
             << "          " << flush;

        if (score > bestScore) {
            bestScore = score;
            bestK = rK; bestC = rC;
            memcpy(bestTurn, turnTable, sizeof(turnTable));
            memcpy(bestWrite, writeTable, sizeof(writeTable));
            memcpy(bestNext, nextState, sizeof(nextState));
            bestStats = st;
        }
    }

    if (!cancelled && bestScore > 0) {
        K = bestK; C = bestC;
        memcpy(turnTable, bestTurn, sizeof(turnTable));
        memcpy(writeTable, bestWrite, sizeof(writeTable));
        memcpy(nextState, bestNext, sizeof(nextState));
        state = 0; initialState = 0;
        initPattern.clear();
        gotoxy(0, VIEW_H + 6);
        cout << "找到最佳规则（风格 " << style << " " << styleName << "）K=" << K << " C=" << C << "\n";
        cout << "  非零=" << bestStats.nonZero
             << "  颜色熵=" << (int)(bestStats.Hn * 100) << "%"
             << "  角向熵=" << (int)(bestStats.Hang * 100) << "%"
             << "  径向CV=" << (int)(bestStats.radialCV * 100) << "%"
             << "  周长=" << bestStats.perimeter
             << "  最远=" << bestStats.maxDist << "\n";
        cout << "  分数=" << (long long)bestScore
             << "  （完成 " << doneTrials << " 个 trial";
        if (timedOut) cout << "，达 " << (TIME_LIMIT_MS / 1000) << " 秒时间上限提前结束";
        cout << "），按 s 开始跑          \n";
    } else {
        K = bakK; C = bakC;
        memcpy(turnTable, bakTurn, sizeof(turnTable));
        memcpy(writeTable, bakWrite, sizeof(writeTable));
        memcpy(nextState, bakNext, sizeof(nextState));
        initialState = bakInitState; state = bakInitState;
        initPattern = bakInit;
        gotoxy(0, VIEW_H + 6);
        if (cancelled)
            cout << "搜索已取消，规则/初始图案已恢复，棋盘已重置（原进度未保留）          \n";
        else if (timedOut)
            cout << "达 " << (TIME_LIMIT_MS / 1000) << " 秒时间上限，未找到有效规则（完成 " << doneTrials << " 个），恢复原规则          \n";
        else
            cout << "没找到满意的随机规则（完成 " << doneTrials << " 个 trial），恢复原规则          \n";
    }

    clearBoardTracked();
    for (auto &c : initPattern) setCellTracked(c.x, c.y, c.v);
    gotoxy(0, VIEW_H + 7);
    cout << "按任意键继续..."; _getch();
    clearProgressLine();
}

bool presetInitialPattern() {
    system("cls");
    cout << "===== 初始图案 =====\n\n";
    cout << "0. 全 0（默认）\n1. 中心一个 1\n2. 中心一个 2\n3. 中心一个 3\n";
    cout << "4. 中心 3x3 全 1\n5. 中心十字 1\n6. 中心 5x5 棋盘格 1/2\n";
    cout << "7. 中心一个 9（仅 C>9 有意义）\nESC 取消\n";
    int ch = _getch();
    if (ch == 27) return false;
    if (ch == '7' && C <= 9) {
        cout << "\n当前 C=" << C << " < 10，图案 7 无意义，已取消\n按任意键继续...";
        _getch(); return false;
    }
    clearBoardTracked();
    initPattern.clear();
    int cx = OFFSET, cy = OFFSET;
    auto setCell = [&](int x, int y, unsigned char v) {
        setCellTracked(x, y, v);
        initPattern.push_back({x, y, v});
    };
    if (ch == '1') setCell(cx, cy, 1);
    else if (ch == '2') setCell(cx, cy, 2);
    else if (ch == '3') setCell(cx, cy, 3);
    else if (ch == '4') {
        for (int i = -1; i <= 1; i++) for (int j = -1; j <= 1; j++) setCell(cx + i, cy + j, 1);
    } else if (ch == '5') {
        setCell(cx, cy, 1); setCell(cx - 1, cy, 1); setCell(cx + 1, cy, 1);
        setCell(cx, cy - 1, 1); setCell(cx, cy + 1, 1);
    } else if (ch == '6') {
        for (int i = -2; i <= 2; i++) for (int j = -2; j <= 2; j++)
            setCell(cx + i, cy + j, ((i + j) & 1) ? 2 : 1);
    } else if (ch == '7') setCell(cx, cy, 9);
    return true;
}

// ===== 存档 / 读档（V2 RLE）=====
const string SAVE_FILE = "turmite_save.txt";

bool saveGame(const string& fn, int px, int py, int dir, long long stepCount) {
    const string tmpFn = fn + ".tmp";
    ofstream f(tmpFn);
    if (!f) return false;

    f << "TURMITE_V2\n";
    f << "K=" << K << "\nC=" << C << "\n";
    f << "state=" << state << "\ninitialState=" << initialState << "\n";
    f << "px=" << px << "\npy=" << py << "\ndir=" << dir << "\n";
    f << "stepCount=" << stepCount << "\n";

    for (int s = 0; s < K; s++) {
        f << "turn="; for (int c = 0; c < C; c++) { if (c) f << ","; f << turnTable[s][c]; } f << "\n";
    }
    for (int s = 0; s < K; s++) {
        f << "write="; for (int c = 0; c < C; c++) { if (c) f << ","; f << writeTable[s][c]; } f << "\n";
    }
    for (int s = 0; s < K; s++) {
        f << "next="; for (int c = 0; c < C; c++) { if (c) f << ","; f << nextState[s][c]; } f << "\n";
    }

    f << "initPattern\n";
    for (auto &c : initPattern)
        f << (c.y - OFFSET) << " " << (OFFSET - c.x) << " " << (char)('0' + c.v) << "\n";
    f << "END\n";

    f << "board_rle\n";
    for (int bx = 0; bx < BLOCKS_PER_SIDE; bx++) {
        for (int by = 0; by < BLOCKS_PER_SIDE; by++) {
            int key = bx * BLOCKS_PER_SIDE + by;
            if (blockCount[key] == 0) continue;
            f << "B " << bx << " " << by << "\n";
            int x0 = bx << BLOCK_SHIFT, y0 = by << BLOCK_SHIFT;
            int runStart = 0, runVal = -1;
            for (int k = 0; k < BLOCK * BLOCK; k++) {
                int i = k / BLOCK, j = k % BLOCK;
                int gi = x0 + i, gj = y0 + j;
                unsigned char v = (gi < MAP && gj < MAP) ? board[idx(gi, gj)] : 0;
                if ((int)v != runVal) {
                    if (runVal > 0) f << runStart << " " << (k - runStart) << " " << runVal << "\n";
                    runStart = k; runVal = v;
                }
            }
            if (runVal > 0) f << runStart << " " << (BLOCK * BLOCK - runStart) << " " << runVal << "\n";
            f << "E\n";
        }
    }
    f << "END\n";

    f << "snapshot\n";
    for (int i = 0; i < VIEW_H; i++) {
        for (int j = 0; j < VIEW_W; j++) {
            int mx = winX + i, my = winY + j;
            if (mx == px && my == py) f << arrow(dir);
            else if (mx >= 0 && mx < MAP && my >= 0 && my < MAP)
                f << (char)('0' + board[idx(mx, my)]);
            else f << ' ';
        }
        f << "\n";
    }
    f << "END\n";

    f.close();
    if (!f) { remove(tmpFn.c_str()); return false; }
    if (!MoveFileExA(tmpFn.c_str(), fn.c_str(), MOVEFILE_REPLACE_EXISTING)) {
        remove(tmpFn.c_str()); return false;
    }
    return true;
}

bool loadGame(const string& fn, int &px, int &py, int &dir, long long &stepCount) {
    ifstream f(fn);
    if (!f) return false;
    string line;
    if (!getline(f, line)) return false;
    string ver = line;
    if (ver != "TURMITE_V1" && ver != "TURMITE_V2") return false;

    string pendingLine; bool hasPending = false;
    auto readLine = [&](string &out) -> bool {
        if (hasPending) { out = pendingLine; hasPending = false; return true; }
        return (bool)getline(f, out);
    };
    auto readKV = [&](const string& key, long long &val, bool optional) -> bool {
        string l;
        if (!readLine(l)) return false;
        size_t p = l.find('=');
        if (p == string::npos) return false;
        if (l.substr(0, p) != key) {
            if (optional) { pendingLine = l; hasPending = true; return true; }
            return false;
        }
        val = atoll(l.substr(p + 1).c_str());
        return true;
    };

    long long kk, cc, st, ppx, ppy, dd, sc;
    long long ist = 0;
    if (!readKV("K", kk, false)) return false;
    if (!readKV("C", cc, false)) return false;
    if (!readKV("state", st, false)) return false;
    if (!readKV("initialState", ist, true)) return false;
    if (!readKV("px", ppx, false)) return false;
    if (!readKV("py", ppy, false)) return false;
    if (!readKV("dir", dd, false)) return false;
    if (!readKV("stepCount", sc, false)) return false;

    if (kk < 1 || kk > MAX_K || cc < 1 || cc > MAX_C) return false;
    if (st < 0 || st >= kk) return false;
    if (ist < 0 || ist >= kk) return false;
    if (ppx < 0 || ppx >= MAP || ppy < 0 || ppy >= MAP) return false;
    if (dd < 0 || dd > 3) return false;

    int tmpTurn[MAX_K][MAX_C] = {{0}};
    int tmpWrite[MAX_K][MAX_C] = {{0}};
    int tmpNext[MAX_K][MAX_C] = {{0}};

    auto readTable = [&](int table[MAX_K][MAX_C], int maxVal) -> bool {
        for (int s = 0; s < kk; s++) {
            string l;
            if (!readLine(l)) return false;
            size_t p = l.find('=');
            if (p == string::npos) return false;
            istringstream iss(l.substr(p + 1));
            string tok;
            for (int c = 0; c < cc; c++) {
                if (!getline(iss, tok, ',')) return false;
                int v = atoi(tok.c_str());
                if (v < 0 || v >= maxVal) return false;
                table[s][c] = v;
            }
        }
        return true;
    };

    if (!readTable(tmpTurn, 4)) return false;
    if (!readTable(tmpWrite, (int)cc)) return false;
    if (!readTable(tmpNext, (int)kk)) return false;

    vector<InitCell> tmpInit;
    if (!getline(f, line) || line != "initPattern") return false;
    while (getline(f, line)) {
        if (line == "END") break;
        istringstream iss(line);
        int sx, sy; char ch;
        if (!(iss >> sx >> sy >> ch)) continue;
        int x = OFFSET - sy, y = OFFSET + sx;
        if (x < 0 || x >= MAP || y < 0 || y >= MAP) continue;
        unsigned char v = (unsigned char)(ch - '0');
        if (v >= cc) return false;
        tmpInit.push_back({x, y, v});
    }

    vector<InitCell> tmpBoard;
    auto pushBoard = [&](int gi, int gj, unsigned char v) {
        if (gi < 0 || gi >= MAP || gj < 0 || gj >= MAP) return false;
        if (v >= cc) return false;
        if (v > 0) tmpBoard.push_back({gi, gj, v});
        if (tmpBoard.size() > 50000000ULL) return false;
        return true;
    };

    if (ver == "TURMITE_V1") {
        if (!getline(f, line) || line != "board") return false;
        while (getline(f, line)) {
            if (line == "END") break;
            istringstream iss(line);
            int sx, sy; char ch;
            if (!(iss >> sx >> sy >> ch)) continue;
            int x = OFFSET - sy, y = OFFSET + sx;
            unsigned char v = (unsigned char)(ch - '0');
            if (!pushBoard(x, y, v)) return false;
        }
    } else {
        if (!getline(f, line) || line != "board_rle") return false;
        while (getline(f, line)) {
            if (line == "END") break;
            if (line.empty()) continue;
            if (line[0] == 'B') {
                int bx, by;
                if (sscanf(line.c_str(), "B %d %d", &bx, &by) != 2) return false;
                if (bx < 0 || bx >= BLOCKS_PER_SIDE || by < 0 || by >= BLOCKS_PER_SIDE) return false;
                int x0 = bx << BLOCK_SHIFT, y0 = by << BLOCK_SHIFT;
                while (getline(f, line)) {
                    if (line == "E") break;
                    if (line.empty()) continue;
                    int runStart, runLen, runVal;
                    if (sscanf(line.c_str(), "%d %d %d", &runStart, &runLen, &runVal) != 3) return false;
                    if (runStart < 0 || runLen < 0 || runStart + runLen > BLOCK * BLOCK) return false;
                    if (runVal <= 0) continue;
                    if (runVal >= cc) return false;
                    for (int k = runStart; k < runStart + runLen; k++) {
                        int i = k / BLOCK, j = k % BLOCK;
                        if (!pushBoard(x0 + i, y0 + j, (unsigned char)runVal)) return false;
                    }
                }
            }
        }
    }

    if (getline(f, line) && line == "snapshot") {
        while (getline(f, line)) { if (line == "END") break; }
    }

    K = (int)kk; C = (int)cc; state = (int)st; initialState = (int)ist;
    px = (int)ppx; py = (int)ppy; dir = (int)dd; stepCount = sc;
    for (int s = 0; s < MAX_K; s++)
        for (int c = 0; c < MAX_C; c++) {
            turnTable[s][c] = tmpTurn[s][c];
            writeTable[s][c] = tmpWrite[s][c];
            nextState[s][c] = tmpNext[s][c];
        }
    initPattern = tmpInit;
    clearBoardTracked();
    for (auto &c : tmpBoard) setCellTracked(c.x, c.y, c.v);
    return true;
}

void fastForwardChunked(long long total, int &px, int &py, int &dir, long long &stepCount) {
    const long long CHUNK = 1000000LL;
    long long done = 0;
    bool hitWall = false;
    while (done < total && !hitWall) {
        long long n = min(CHUNK, total - done);
        long long actual = 0;
        for (long long k = 0; k < n; k++) {
            if (!stepFast(px, py, dir)) { hitWall = true; break; }
            stepCount++;
            actual++;
        }
        done += actual;
        if (stepCount - lastSnapshotStep >= SNAPSHOT_INTERVAL)
            takeSnapshot(stepCount, px, py, dir, state);
        winX = px - HALF_H; winY = py - HALF_W;
        int x = py - OFFSET, y = OFFSET - px;
        gotoxy(0, VIEW_H + 5);
        cout << "快进中... " << stepCount << " 步  坐标 (" << x << "," << y
             << ")  状态 S" << state << "          " << flush;
        if (_kbhit()) {
            int ch = _getch();
            if (ch == 'p' || ch == 'P') {
                gotoxy(0, VIEW_H + 5);
                cout << "快进被中断，已跑 " << stepCount << " 步          \n";
                clearProgressLine();
                return;
            }
        }
    }
    if (hitWall) {
        gotoxy(0, VIEW_H + 5);
        cout << "已到达边界，快进停止          \n";
        cout << "按任意键继续...";
        _getch();
    }
    clearProgressLine();
}

void replayTo(long long target, int &px, int &py, int &dir, long long &stepCount) {
    int snapIdx = findSnapshot(target);
    long long startStep;
    if (snapIdx >= 0) {
        restoreSnapshot(snapshots[snapIdx], px, py, dir, state);
        startStep = snapshots[snapIdx].step;
        stepCount = startStep;
        snapshots.resize(snapIdx + 1);
    } else {
        clearBoardTracked();
        for (auto &c : initPattern) setCellTracked(c.x, c.y, c.v);
        px = OFFSET; py = OFFSET; dir = 0; stepCount = 0;
        state = initialState;
        startStep = 0;
        snapshots.clear();
    }
    winX = px - HALF_H; winY = py - HALF_W;

    long long total = target - startStep;
    const long long CHUNK = 1000000LL;
    long long done = 0;
    bool hitWall = false;
    while (done < total && !hitWall) {
        long long n = min(CHUNK, total - done);
        long long actual = 0;
        for (long long k = 0; k < n; k++) {
            if (!stepFast(px, py, dir)) { hitWall = true; break; }
            stepCount++;
            actual++;
        }
        done += actual;
        winX = px - HALF_H; winY = py - HALF_W;
        int x = py - OFFSET, y = OFFSET - px;
        gotoxy(0, VIEW_H + 5);
        cout << "重跑中... " << stepCount << "/" << target
             << " 步  坐标 (" << x << "," << y << ")  状态 S" << state
             << "          " << flush;
        if (_kbhit()) {
            int ch = _getch();
            if (ch == 'p' || ch == 'P') {
                gotoxy(0, VIEW_H + 5);
                cout << "重跑被中断，当前 " << stepCount << " 步          \n";
                cout << "按任意键继续...";
                _getch();
                lastSnapshotStep = stepCount;
                clearProgressLine();
                return;
            }
        }
    }
    if (hitWall) {
        gotoxy(0, VIEW_H + 5);
        cout << "重跑中撞到边界，停在 " << stepCount << " 步          \n";
        cout << "按任意键继续...";
        _getch();
    } else {
        gotoxy(0, VIEW_H + 5);
        cout << "已重跑到第 " << stepCount << " 步          \n";
        cout << "按任意键查看棋盘...";
        _getch();
    }
    lastSnapshotStep = stepCount;
    clearProgressLine();
}

void jumpToTarget(long long target, int &px, int &py, int &dir, long long &stepCount) {
    if (target == stepCount) {
        gotoxy(0, VIEW_H + 5);
        cout << "已经在第 " << stepCount << " 步          \n";
        cout << "按任意键继续..."; _getch();
        clearProgressLine(); return;
    }
    if (target < stepCount) {
        if (!snapshots.empty() && target < snapshots.front().step) {
            gotoxy(0, VIEW_H + 5);
            cout << "目标早于最早快照（第 " << snapshots.front().step
                 << " 步），将从初始重跑，可能很慢          \n";
            cout << "按任意键继续，ESC 取消...";
            int c = _getch();
            if (c == 27) { clearProgressLine(); return; }
        }
        replayTo(target, px, py, dir, stepCount);
        return;
    }
    long long total = target - stepCount;
    const long long CHUNK = 1000000LL;
    long long done = 0;
    bool hitWall = false;
    while (done < total && !hitWall) {
        long long n = min(CHUNK, total - done);
        long long actual = 0;
        for (long long k = 0; k < n; k++) {
            if (!stepFast(px, py, dir)) { hitWall = true; break; }
            stepCount++;
            actual++;
        }
        done += actual;
        if (stepCount - lastSnapshotStep >= SNAPSHOT_INTERVAL)
            takeSnapshot(stepCount, px, py, dir, state);
        winX = px - HALF_H; winY = py - HALF_W;
        int x = py - OFFSET, y = OFFSET - px;
        gotoxy(0, VIEW_H + 5);
        cout << "跳到 " << stepCount << "/" << target
             << " 步  坐标 (" << x << "," << y << ")  状态 S" << state
             << "          " << flush;
        if (_kbhit()) {
            int ch = _getch();
            if (ch == 'p' || ch == 'P') {
                gotoxy(0, VIEW_H + 5);
                cout << "跳步被中断，当前 " << stepCount << " 步          \n";
                cout << "按任意键继续...";
                _getch();
                clearProgressLine();
                return;
            }
        }
    }
    if (hitWall) {
        gotoxy(0, VIEW_H + 5);
        cout << "跳步中撞到边界，停在 " << stepCount << " 步          \n";
        cout << "按任意键继续...";
        _getch();
    } else {
        gotoxy(0, VIEW_H + 5);
        cout << "已到达第 " << stepCount << " 步          \n";
        cout << "按任意键查看棋盘...";
        _getch();
    }
    clearProgressLine();
}

bool editRule() {
    bool changed = false;
    while (true) {
        system("cls");
        cout << "===== 编辑 Turmite 规则 =====\n\n";
        cout << "状态数 K: " << K << "    颜色数 C: " << C << "\n\n当前规则：\n";
        for (int s = 0; s < K; s++)
            for (int c = 0; c < C; c++)
                cout << "  S" << s << "C" << c << ": " << turnName(turnTable[s][c])
                     << " 写" << writeTable[s][c] << " →S" << nextState[s][c] << "\n";
        cout << "\n1 改状态数 K\n2 改颜色数 C\ne 逐格编辑\nESC 返回\n";
        int ch = _getch();
        if (ch == 27) return changed;

        if (ch == '1') {
            cout << "\n输入新 K (1~" << MAX_K << "): ";
            string s; int c;
            while ((c = _getch()) != 13) {
                if (c >= '0' && c <= '9') { s += (char)c; cout << (char)c; }
                else if (c == 8 && !s.empty()) { s.pop_back(); cout << "\b \b"; }
            }
            int nk = atoi(s.c_str());
            if (nk >= 1 && nk <= MAX_K) {
                K = nk;
                for (int s2 = 0; s2 < MAX_K; s2++)
                    for (int c2 = 0; c2 < MAX_C; c2++) {
                        if (nextState[s2][c2] >= K) nextState[s2][c2] = 0;
                        if (s2 >= K) { turnTable[s2][c2] = 0; writeTable[s2][c2] = 0; nextState[s2][c2] = 0; }
                    }
                if (state >= K) state = 0;
                if (initialState >= K) initialState = 0;
                changed = true;
                cout << "\nK 已改为 " << K << "，越界值已归 0，请用 e 编辑\n按任意键继续...";
                _getch();
            }
        } else if (ch == '2') {
            cout << "\n输入新 C (1~" << MAX_C << "): ";
            string s; int c;
            while ((c = _getch()) != 13) {
                if (c >= '0' && c <= '9') { s += (char)c; cout << (char)c; }
                else if (c == 8 && !s.empty()) { s.pop_back(); cout << "\b \b"; }
            }
            int nc = atoi(s.c_str());
            if (nc >= 1 && nc <= MAX_C) {
                C = nc;
                for (int s2 = 0; s2 < MAX_K; s2++)
                    for (int c2 = 0; c2 < MAX_C; c2++) {
                        if (writeTable[s2][c2] >= C) writeTable[s2][c2] = 0;
                        if (c2 >= C) { turnTable[s2][c2] = 0; writeTable[s2][c2] = 0; nextState[s2][c2] = 0; }
                    }
                changed = true;
                cout << "\nC 已改为 " << C << "，越界值已归 0，请用 e 编辑\n按任意键继续...";
                _getch();
            }
        } else if (ch == 'e' || ch == 'E') {
            int s = 0, c = 0;
            while (true) {
                system("cls");
                cout << "===== 编辑 S" << s << " C" << c << " =====\n\n";
                cout << "1. 转向: " << turnName(turnTable[s][c]) << "\n";
                cout << "2. 写色: " << writeTable[s][c] << "\n";
                cout << "3. 下一状态: S" << nextState[s][c] << "\n\nN 下一格  P 上一格  ESC 返回\n";
                int k = _getch();
                if (k == 27) break;
                if (k == '1') { turnTable[s][c] = (turnTable[s][c] + 1) % 4; changed = true; }
                else if (k == '2') { writeTable[s][c] = (writeTable[s][c] + 1) % C; changed = true; }
                else if (k == '3') { nextState[s][c] = (nextState[s][c] + 1) % K; changed = true; }
                else if (k == 'n' || k == 'N') { c++; if (c >= C) { c = 0; s++; if (s >= K) s = 0; } }
                else if (k == 'p' || k == 'P') { c--; if (c < 0) { c = C - 1; s--; if (s < 0) s = K - 1; } }
            }
        }
    }
}

int main() {
    srand((unsigned)time(NULL));
    system("mode con cols=110 lines=50");
    hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
    hideCursor();

    board.assign(MAP * MAP, 0);
    blockCount.assign(BLOCKS_PER_SIDE * BLOCKS_PER_SIDE, 0);
    resetTurnTable();

    int px = OFFSET, py = OFFSET, dir = 0, delay = 10;
    long long stepCount = 0;

    winX = px - HALF_H;
    winY = py - HALF_W;
    system("cls");
    drawFull(px, py, dir, delay, stepCount);

    bool running = false;

    while (true) {
        if (_kbhit()) {
            int ch = _getch();
            if (ch == 's' || ch == 'S') running = true;
            else if (ch == 'p' || ch == 'P') { running = false; drawFull(px, py, dir, delay, stepCount); }
            else if (ch == '+' || ch == '=') { delay -= 2; if (delay < 1) delay = 1; drawStatus(px, py, delay, stepCount); }
            else if (ch == '-' || ch == '_') { delay += 2; if (delay > 200) delay = 200; drawStatus(px, py, delay, stepCount); }
            else if (ch == 'a' || ch == 'A') { fastForwardChunked(10, px, py, dir, stepCount); drawFull(px, py, dir, delay, stepCount); }
            else if (ch == 'b' || ch == 'B') { fastForwardChunked(100, px, py, dir, stepCount); drawFull(px, py, dir, delay, stepCount); }
            else if (ch == 'c' || ch == 'C') { fastForwardChunked(1000, px, py, dir, stepCount); drawFull(px, py, dir, delay, stepCount); }
            else if (ch == 'd' || ch == 'D') { fastForwardChunked(10000, px, py, dir, stepCount); drawFull(px, py, dir, delay, stepCount); }
            else if (ch == 'e' || ch == 'E') { fastForwardChunked(100000, px, py, dir, stepCount); drawFull(px, py, dir, delay, stepCount); }
            else if (ch == 'f' || ch == 'F') { fastForwardChunked(1000000, px, py, dir, stepCount); drawFull(px, py, dir, delay, stepCount); }
            else if (ch == 'g' || ch == 'G') { fastForwardChunked(10000000, px, py, dir, stepCount); drawFull(px, py, dir, delay, stepCount); }
            else if (ch == 'h' || ch == 'H') { fastForwardChunked(100000000, px, py, dir, stepCount); drawFull(px, py, dir, delay, stepCount); }
            else if (ch == 'i' || ch == 'I') { fastForwardChunked(1000000000LL, px, py, dir, stepCount); drawFull(px, py, dir, delay, stepCount); }
            else if (ch == 'j' || ch == 'J') {
                gotoxy(0, VIEW_H + 5);
                cout << "当前步数: " << stepCount << "，输入目标步数（回车确认，ESC取消）:          \n";
                string s;
                while (true) {
                    int c = _getch();
                    if (c == 13) break;
                    if (c == 27) { s.clear(); break; }
                    if (c >= '0' && c <= '9') { s += (char)c; gotoxy(0, VIEW_H + 6); cout << s << "          "; }
                    else if (c == 8 && !s.empty()) { s.pop_back(); gotoxy(0, VIEW_H + 6); cout << s << "          "; }
                }
                if (!s.empty()) {
                    long long target = atoll(s.c_str());
                    jumpToTarget(target, px, py, dir, stepCount);
                }
                clearProgressLine();
                drawFull(px, py, dir, delay, stepCount);
            } else if (ch == 't' || ch == 'T') {
                bool changed = editRule();
                if (changed) {
                    running = false;
                    clearBoardTracked();
                    initPattern.clear();
                    clearSnapshots();
                    px = OFFSET; py = OFFSET; dir = 0; stepCount = 0;
                    state = 0; initialState = 0;
                    winX = px - HALF_H; winY = py - HALF_W;
                }
                system("cls");
                drawFull(px, py, dir, delay, stepCount);
            } else if (ch == 'l') {
                gotoxy(0, VIEW_H + 5);
                cout << "快捷: 0=10色  1=斐波那契  2=随机规则搜索  ESC取消          \n";
                int c = _getch();
                bool applied = false;
                if (c == '2') {
                    gotoxy(0, VIEW_H + 6);
                    cout << "随机搜索会清空当前棋盘，继续？(Y/N)          \n";
                    int confirm = _getch();
                    if (confirm == 'y' || confirm == 'Y') {
                        gotoxy(0, VIEW_H + 7);
                        cout << "评分风格: A密集多色  B花形  C迷宫  D综合  ESC取消          \n";
                        int sc = _getch();
                        char style = 0;
                        if (sc >= 'a' && sc <= 'd') style = sc - 'a' + 'A';
                        else if (sc >= 'A' && sc <= 'D') style = (char)sc;
                        if (style) {
                            running = false;
                            randomRuleSearch(style);
                            clearSnapshots();
                            px = OFFSET; py = OFFSET; dir = 0; stepCount = 0;
                            winX = px - HALF_H; winY = py - HALF_W;
                            applied = true;
                        }
                    }
                } else if (c == '0' || c == '1') {
                    running = false;
                    if (c == '0') preset10Color(); else presetFibonacci();
                    clearBoardTracked(); initPattern.clear(); clearSnapshots();
                    px = OFFSET; py = OFFSET; dir = 0; stepCount = 0;
                    state = 0; initialState = 0;
                    winX = px - HALF_H; winY = py - HALF_W;
                    applied = true;
                }
                clearProgressLine();
                if (applied) system("cls");
                drawFull(px, py, dir, delay, stepCount);
            } else if (ch == 'o' || ch == 'O') {
                bool ok = presetInitialPattern();
                if (ok) {
                    running = false;
                    clearSnapshots();
                    px = OFFSET; py = OFFSET; dir = 0; stepCount = 0;
                    state = 0; initialState = 0;
                    winX = px - HALF_H; winY = py - HALF_W;
                }
                system("cls");
                drawFull(px, py, dir, delay, stepCount);
            } else if (ch == 'm' || ch == 'M') {
                running = false;
                clearBoardTracked(); initPattern.clear(); clearSnapshots();
                px = OFFSET; py = OFFSET; dir = 0; stepCount = 0;
                state = 0; initialState = 0;
                winX = px - HALF_H; winY = py - HALF_W;
                system("cls");
                drawFull(px, py, dir, delay, stepCount);
            } else if (ch == 'z' || ch == 'Z') {
                bool ok = saveGame(SAVE_FILE, px, py, dir, stepCount);
                gotoxy(0, VIEW_H + 5);
                if (ok) cout << "已存档到 " << SAVE_FILE << "（RLE 压缩）          \n";
                else cout << "存档失败（磁盘满/权限/文件被锁/非零格超 5000 万）          \n";
                cout << "按任意键继续..."; _getch();
                clearProgressLine();
                drawFull(px, py, dir, delay, stepCount);
            } else if (ch == 'x' || ch == 'X') {
                running = false;
                bool ok = loadGame(SAVE_FILE, px, py, dir, stepCount);
                if (ok) clearSnapshots();
                gotoxy(0, VIEW_H + 5);
                if (ok) {
                    winX = px - HALF_H; winY = py - HALF_W;
                    cout << "已读档 " << SAVE_FILE << "          \n";
                } else {
                    cout << "读档失败（文件损坏或不兼容），状态未改变          \n";
                }
                cout << "按任意键继续..."; _getch();
                clearProgressLine();
                system("cls");
                drawFull(px, py, dir, delay, stepCount);
            } else if (ch == 27) {
                gotoxy(0, VIEW_H + 5);
                cout << "退出前要存档吗？(Y/N)          \n";
                int c = _getch();
                if (c == 'y' || c == 'Y') {
                    bool ok = saveGame(SAVE_FILE, px, py, dir, stepCount);
                    gotoxy(0, VIEW_H + 6);
                    if (ok) cout << "已存档到 " << SAVE_FILE << "，退出          \n";
                    else cout << "存档失败（磁盘满/权限/文件被锁），仍退出          \n";
                    cout << "按任意键继续...";
                    _getch();
                }
                break;
            }
        }

        if (running) {
            int oldPx = px, oldPy = py;
            bool moved = stepSafe(px, py, dir);
            if (!moved) {
                running = false;
                drawFull(px, py, dir, delay, stepCount);
                gotoxy(0, VIEW_H + 5);
                cout << "已到达边界，自动暂停          \n";
                continue;
            }
            stepCount++;
            if (stepCount - lastSnapshotStep >= SNAPSHOT_INTERVAL)
                takeSnapshot(stepCount, px, py, dir, state);

            int row = px - winX, col = py - winY;
            bool atEdge = (row == 0 || row == VIEW_H - 1 || col == 0 || col == VIEW_W - 1);
            if (atEdge) {
                winX = px - HALF_H; winY = py - HALF_W;
                drawFull(px, py, dir, delay, stepCount);
                Sleep(300);
            } else {
                drawCellAt(oldPx, oldPy, px, py, dir);
                drawCellAt(px, py, px, py, dir);
                if (stepCount % 10 == 0) drawStatus(px, py, delay, stepCount);
            }
            Sleep(delay);
        } else {
            Sleep(20);
        }
    }
    
    return 0;
}
/*当前状态	输入	动作	输出	下一状态
S0	C0	直行	5	S2
S0	C1	直行	3	S1
S0	C2	直行	1	S0
S0	C3	直行	0	S0
S0	C4	直行	1	S1
S0	C5	掉头	3	S2
S0	C6	直行	0	S2
S1	C0	直行	0	S1
S1	C1	直行	4	S1
S1	C2	左转	5	S1
S1	C3	掉头	2	S1
S1	C4	掉头	2	S2
S1	C5	左转	1	S1
S1	C6	左转	3	S1
S2	C0	右转	0	S0
S2	C1	右转	2	S2
S2	C2	左转	6	S0
S2	C3	直行	3	S2
S2	C4	右转	4	S1
S2	C5	左转	2	S2
S2	C6	左转	2	S1
（格子自动机）*/
/*当前状态	输入 C	动作	写入值	下一状态
S0	C0	左转	1	S0
S0	C1	直行	3	S0
S0	C2	右转	6	S0
S0	C3	右转	7	S0
S0	C4	左转	0	S0
S0	C5	右转	0	S0
S0	C6	直行	2	S0
S0	C7	直行	1	S0
（731）*/ 
/*当前状态	输入	动作	写入值	下一状态
S0	C0	直行	3	S2
S0	C1	掉头	0	S1
S0	C2	掉头	2	S1
S0	C3	右转	3	S2
S1	C0	右转	2	S2
S1	C1	直行	3	S3
S1	C2	掉头	3	S0
S1	C3	掉头	3	S1
S2	C0	掉头	3	S0
S2	C1	右转	0	S3
S2	C2	左转	0	S2
S2	C3	掉头	3	S3
S3	C0	直行	1	S1
S3	C1	掉头	1	S0
S3	C2	掉头	0	S2
S3	C3	左转	0	S3
（菱形旋转）*/ 
/*当前状态	输入	动作	写入值	下一状态
S0	C0	直行	0	S2
S0	C1	掉头	1	S2
S1	C0	左转	1	S1
S1	C1	直行	0	S0
S2	C0	右转	1	S1
S2	C1	掉头	1	S0
（三角阵）*/ 
/*当前状态	输入	动作	写入值	下一状态
S0	C0	掉头	1	S1
S0	C1	右转	2	S1
S0	C2	直行	1	S0
S1	C0	直行	2	S0
S1	C1	掉头	0	S2
S1	C2	右转	2	S2
S2	C0	右转	1	S1
S2	C1	直行	1	S2
S2	C2	直行	0	S0
（超级高速公路）*/ 
/*当前状态	输入	动作	写入值	下一状态
S0	C0	右转	4	S1
S0	C1	左转	3	S3
S0	C2	右转	5	S0
S0	C3	右转	6	S0
S0	C4	掉头	0	S1
S0	C5	左转	5	S0
S0	C6	掉头	0	S3
S1	C0	左转	5	S2
S1	C1	右转	2	S1
S1	C2	掉头	2	S2
S1	C3	左转	2	S1
S1	C4	右转	0	S2
S1	C5	左转	5	S2
S1	C6	左转	0	S0
S2	C0	直行	0	S1
S2	C1	掉头	6	S1
S2	C2	右转	5	S0
S2	C3	直行	6	S2
S2	C4	左转	1	S2
S2	C5	左转	5	S3
S2	C6	左转	4	S0
S3	C0	掉头	6	S3
S3	C1	左转	2	S1
S3	C2	左转	4	S1
S3	C3	直行	0	S2
S3	C4	左转	5	S2
S3	C5	右转	3	S3
S3	C6	掉头	6	S0
（过山车）*/ 
