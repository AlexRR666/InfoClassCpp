#include <iostream>
#include <queue>
#include <cstring>
using namespace std;

int n;
char grid[1005][1005];
int dist[1005][1005];
int dx[] = {1, -1, 0, 0};
int dy[] = {0, 0, 1, -1};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n;
    for (int i = 0; i < n; i++) {
        cin >> grid[i];
    }

    int x1, y1, x2, y2;
    cin >> x1 >> y1 >> x2 >> y2;
    x1--; y1--; x2--; y2--;

    memset(dist, -1, sizeof(dist));

    queue<pair<int,int> > q;      // 注意：C++11 下 >> 可连写，但老编译器要空格
    q.push(make_pair(x1, y1));    // C++11 兼容写法，也可用 {x1, y1}
    dist[x1][y1] = 0;

    while (!q.empty()) {
        int x = q.front().first;   // ← 拆开结构化绑定
        int y = q.front().second;
        q.pop();

        if (x == x2 && y == y2) break;

        for (int d = 0; d < 4; d++) {
            int nx = x + dx[d];
            int ny = y + dy[d];

            if (nx < 0 || nx >= n || ny < 0 || ny >= n) continue;
            if (grid[nx][ny] == '1') continue;
            if (dist[nx][ny] != -1) continue;

            dist[nx][ny] = dist[x][y] + 1;
            q.push(make_pair(nx, ny));
        }
    }

    cout << dist[x2][y2] << '\n';
    return 0;
}
