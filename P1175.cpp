#include <iostream>
#include <stack>
#include <vector>
#include <string>
#include <cctype>
using namespace std;

int pri(char c) {
    if (c == '(') return 0;
    if (c == '+' || c == '-') return 1;
    if (c == '*' || c == '/') return 2;
    if (c == '^') return 3;
    return -1;
}

long long powll(long long a, long long b) {
    long long res = 1;
    for (int i = 0; i < b; ++i) res *= a;
    return res;
}

struct Node {
    bool is_num;
    long long val;
    char op;
};

vector<Node> infix_to_post(const string &s) {
    stack<char> st;
    vector<Node> post;
    for (char ch : s) {
        if (isdigit(ch)) {
            post.push_back({true, ch - '0', 0});
        } else if (ch == '(') {
            st.push(ch);
        } else if (ch == ')') {
            while (st.top() != '(') {
                post.push_back({false, 0, st.top()});
                st.pop();
            }
            st.pop();
        } else {
            // op
            while (!st.empty()) {
                char topc = st.top();
                if (ch == '^') {
                    if (pri(topc) > pri(ch)) {
                        post.push_back({false, 0, topc});
                        st.pop();
                    } else break;
                } else {
                    if (pri(topc) >= pri(ch)) {
                        post.push_back({false, 0, topc});
                        st.pop();
                    } else break;
                }
            }
            st.push(ch);
        }
    }
    while (!st.empty()) {
        post.push_back({false, 0, st.top()});
        st.pop();
    }
    return post;
}

void print(const vector<Node> &v) {
    for (int i = 0; i < (int)v.size(); ++i) {
        if (i > 0) cout << " ";
        if (v[i].is_num) cout << v[i].val;
        else cout << v[i].op;
    }
    cout << "\n";
}

int main() {
    string s;
    cin >> s;
    vector<Node> cur = infix_to_post(s);

    while (cur.size() > 1) {
        print(cur);
        int pos = -1;
        for (int i = 0; i < (int)cur.size(); ++i) {
            if (!cur[i].is_num) {
                pos = i;
                break;
            }
        }
        // 题目保证合法，pos 一定存在，pos >= 2
        long long y = cur[pos - 1].val;
        long long x = cur[pos - 2].val;
        long long ans;
        char op = cur[pos].op;
        if (op == '+') ans = x + y;
        else if (op == '-') ans = x - y;
        else if (op == '*') ans = x * y;
        else if (op == '/') ans = x / y;
        else if (op == '^') ans = powll(x, y);

        cur.erase(cur.begin() + pos - 2, cur.begin() + pos + 1);
        cur.insert(cur.begin() + pos - 2, {true, ans, 0});
    }
    print(cur);
    return 0;
}

