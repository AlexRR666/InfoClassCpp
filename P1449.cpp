#include <bits/stdc++.h>
using namespace std;

stack<long long> st;

int main() {
    char c;
    long long num = 0;
    while (cin >> c && c != '@') {
        if (isdigit(c)) {
            num = num * 10 + (c - '0');
        } else if (c == '.') {
            st.push(num);
            num = 0;
        } else {
            // + - * /
            long long y = st.top(); st.pop();
            long long x = st.top(); st.pop();
            long long res;
            if (c == '+') res = x + y;
            else if (c == '-') res = x - y;
            else if (c == '*') res = x * y;
            else res = x / y;
            st.push(res);
        }
    }
    cout << st.top() << endl;
    return 0;
}

