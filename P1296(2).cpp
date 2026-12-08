#include <iostream>
#include <algorithm>
using namespace std;

long long n, d, ans = 0;
long long cow[1000001] = {};

void sound(long long a, long long &j) {   // j 传引用，单调右移
    if (j < a + 1) j = a + 1;
    while (j < n && cow[j] - cow[a] <= d) j++;
    ans += (j - a - 1);                    // [a+1, j-1] 都能交流
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n >> d;
    for (long long i = 0; i < n; i++) cin >> cow[i];
    sort(cow, cow + n);

    long long j = 0;
    for (long long i = 0; i < n; i++) sound(i, j);

    cout << ans;
    return 0;
}
