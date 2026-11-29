#include <iostream>
#include <string>
using namespace std;
const int MOD = 10000;

int main() {
    string s;
    cin >> s;
    long long sum = 0;
    long long term = 0;
    long long num = 0;
    char op = '+';
    for (char ch : s) {
        if (isdigit(ch)) {
            num = (num * 10 + (ch - '0')) % MOD;
        } else {
            if (op == '+') {
                sum = (sum + term) % MOD;
                term = num;
            } else if (op == '*') {
                term = term * num % MOD;
            }
            op = ch;
            num = 0;
        }
    }
    // 处理最后一个数
    if (op == '+') {
        sum = (sum + term) % MOD;
        term = num;
    } else {
        term = term * num % MOD;
    }
    sum = (sum + term) % MOD;
    cout << sum << endl;
    return 0;
}

