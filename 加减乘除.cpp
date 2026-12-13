#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <cstdint>
#include <cassert>
#include <algorithm>
#include <utility>

// ===== 1. 基础逻辑门：只用 AND / NOT =====
bool NOT(bool a) { return !a; }
bool AND(bool a, bool b) { return a && b; }
bool OR  (bool a, bool b) { return NOT(AND(NOT(a), NOT(b))); }
bool XOR (bool a, bool b) { return OR(AND(a, NOT(b)), AND(NOT(a), b)); }

// ===== 2. 全加器 =====
struct Bit2 { bool sum, carry; };
Bit2 halfAdder(bool a, bool b) { return { XOR(a,b), AND(a,b) }; }
Bit2 fullAdder(bool a, bool b, bool cin) {
    Bit2 h1 = halfAdder(a, b);
    Bit2 h2 = halfAdder(h1.sum, cin);
    return { h2.sum, OR(h1.carry, h2.carry) };
}

// ===== 3. 位向量运算（低位在前）=====
std::vector<bool> add(const std::vector<bool>& a, const std::vector<bool>& b) {
    size_t n = std::max(a.size(), b.size());
    std::vector<bool> res(n + 1, false);
    bool carry = false;
    for (size_t i = 0; i < n; ++i) {
        bool ai = i < a.size() ? a[i] : false;
        bool bi = i < b.size() ? b[i] : false;
        Bit2 s = fullAdder(ai, bi, carry);
        res[i] = s.sum;
        carry  = s.carry;
    }
    res[n] = carry;
    return res;
}

std::vector<bool> bitwiseNot(const std::vector<bool>& v) {
    std::vector<bool> r(v.size());
    for (size_t i = 0; i < v.size(); ++i) r[i] = NOT(v[i]);
    return r;
}

// 减法：A - B = A + ~B + 1（补码）
// 前置条件：a.size() == b.size() 且 a >= b，否则补码回绕结果无意义。
std::vector<bool> sub(const std::vector<bool>& a, const std::vector<bool>& b) {
    assert(a.size() == b.size());
    std::vector<bool> nb = bitwiseNot(b);
    std::vector<bool> one(nb.size(), false); one[0] = true;
    std::vector<bool> sum = add(a, nb);
    std::vector<bool> res = add(sum, one);
    res.resize(a.size());   // 丢弃最高进位（a >= b 时该进位为 0 或有意义？）
    return res;
}

std::vector<bool> shiftLeft(const std::vector<bool>& v, size_t k) {
    std::vector<bool> r(k, false);
    r.insert(r.end(), v.begin(), v.end());
    return r;
}

// 乘法：移位 + 加法累加
// 依赖前提：输入为 32 位 int，|a|·|b| ≤ 2^62 < 2^63，long long 可容纳。
std::vector<bool> mul(const std::vector<bool>& a, const std::vector<bool>& b) {
    std::vector<bool> res(a.size() + b.size(), false);
    for (size_t i = 0; i < b.size(); ++i)
        if (b[i]) res = add(res, shiftLeft(a, i));
    return res;
}

// 无符号比较 a >= b，要求等长
bool geq(const std::vector<bool>& a, const std::vector<bool>& b) {
    assert(a.size() == b.size());
    for (int i = (int)a.size() - 1; i >= 0; --i)
        if (a[i] != b[i]) return a[i];
    return true;
}

// 长除法：返回 {商, 余数}
std::pair<std::vector<bool>, std::vector<bool>>
divmod(const std::vector<bool>& a, const std::vector<bool>& b) {
    assert(a.size() == b.size());
    size_t n = a.size();
    std::vector<bool> q(n, false), r(n, false);
    for (int i = (int)n - 1; i >= 0; --i) {
        for (int j = (int)n - 1; j > 0; --j) r[j] = r[j-1];
        r[0] = a[i];
        if (geq(r, b)) { r = sub(r, b); q[i] = true; }
    }
    return { q, r };
}

// ===== 4. 工具：int <-> 位向量 =====
std::vector<bool> toBits(uint64_t x, int n = 64) {
    assert(n >= 0 && n <= 64);   // 防止 x >> i 对 i>=64 的 UB
    std::vector<bool> v(n);
    for (int i = 0; i < n; ++i) v[i] = (x >> i) & 1ULL;
    return v;
}

uint64_t toUInt(const std::vector<bool>& v) {
    uint64_t r = 0;
    size_t n = std::min<size_t>(v.size(), 64);
    for (size_t i = 0; i < n; ++i)
        if (v[i]) r |= (1ULL << i);
    return r;
}

// ===== 5. 核心：输入 int a, b，输出 "和 差 积 商" =====
std::string calc(int a, int b) {
    const int N = 64;

    bool negA = a < 0, negB = b < 0;
    uint64_t ua = negA ? (uint64_t)(-(int64_t)a) : (uint64_t)a;
    uint64_t ub = negB ? (uint64_t)(-(int64_t)b) : (uint64_t)b;
    auto A = toBits(ua, N);
    auto B = toBits(ub, N);

    // ---- 和 ----
    long long sum;
    if (negA == negB) {
        auto s = add(A, B);
        long long v = (long long)toUInt(s);
        sum = negA ? -v : v;
    } else {
        if (geq(A, B)) { auto d = sub(A, B); long long v=(long long)toUInt(d); sum = negA ? -v : v; }
        else           { auto d = sub(B, A); long long v=(long long)toUInt(d); sum = negB ? -v : v; }
    }

    // ---- 差：a - b = a + (-b) ----
    long long diff;
    {
        bool negB2 = !negB;        // -b 的符号
        // 复用 B：数值仍是 |b|，符号由 negB2 单独携带
        if (negA == negB2) {
            auto s = add(A, B);
            long long v = (long long)toUInt(s);
            diff = negA ? -v : v;
        } else {
            if (geq(A, B)) { auto d = sub(A, B); long long v=(long long)toUInt(d); diff = negA  ? -v : v; }
            else           { auto d = sub(B, A); long long v=(long long)toUInt(d); diff = negB2 ? -v : v; }
        }
    }

    // ---- 积：依赖输入为 32 位 int，|a|·|b| ≤ 2^62，不溢出 long long ----
    long long prod;
    {
        auto p = mul(A, B);
        long long v = (long long)toUInt(p);   // 只读低 64 位；32 位输入下够用
        prod = (negA ^ negB) ? -v : v;
    }

    // ---- 商：向零截断；约定 b==0 时返回 0（非数学答案，仅为占位）----
    long long quot;
    if (b == 0) {
        quot = 0;   // 约定：除零返回 0
    } else {
        auto qr = divmod(A, B);
        long long v = (long long)toUInt(qr.first);
        quot = (negA ^ negB) ? -v : v;
    }

    std::ostringstream oss;
    oss << sum << " " << diff << " " << prod << " " << quot;
    return oss.str();
}

// ===== 6. main =====
int main() {
    int a, b;
    if (!(std::cin >> a >> b)) return 0;
    std::cout << calc(a, b) << std::endl;
    return 0;
}
