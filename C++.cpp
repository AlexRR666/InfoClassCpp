#include <stdio.h>

int main(void)
{
#if defined(__cplusplus)
    long long cpp_ver = __cplusplus;
    printf("==== C++ 检测 ====\n");
    printf("__cplusplus = %lld\n", cpp_ver);

    if (cpp_ver >= 202601L)
        printf("C++ 版本：C++26（预估）\n");
    else if (cpp_ver >= 202302L)
        printf("C++ 版本：C++23\n");
    else if (cpp_ver >= 202002L)
        printf("C++ 版本：C++20\n");
    else if (cpp_ver >= 201703L)
        printf("C++ 版本：C++17\n");
    else if (cpp_ver >= 201402L)
        printf("C++ 版本：C++14\n");
    else if (cpp_ver == 201300L)
        printf("C++ 版本：C++14（GCC4.9 c++1y 草稿标记）\n");
    else if (cpp_ver >= 201103L)
        printf("C++ 版本：C++11\n");
    else if (cpp_ver == 199711L)
        printf("C++ 版本：C++98 / C++03\n");
    else
        printf("C++ 版本：标准化之前的古老 C++\n");
#else
    printf("==== C 语言检测 ====\n");
#if defined(__STDC_VERSION__)
    long long c_ver = __STDC_VERSION__;
    printf("__STDC_VERSION__ = %lld\n", c_ver);
    if (c_ver >= 202311L)
        printf("C 版本：C23\n");
    else if (c_ver >= 201710L)
        printf("C 版本：C17\n");
    else if (c_ver >= 201112L)
        printf("C 版本：C11\n");
    else if (c_ver >= 199901L)
        printf("C 版本：C99\n");
    else if (c_ver >= 199409L)
        printf("C 版本：C94（AMD1）\n");
#else
#if defined(__STDC__) && (__STDC__ == 1)
    printf("C 版本：C89（C90，ANSI C）\n");
#else
    printf("C 版本：K&R C（预标准）\n");
#endif
#endif
#endif

    printf("\n==== 目标架构 ====\n");
#if defined(_WIN64) || defined(__x86_64__) || defined(__amd64__)
    printf("目标：64 位 x86_64\n");
#elif defined(_WIN32) || defined(__i386__)
    printf("目标：32 位 x86\n");
#elif defined(__aarch64__)
    printf("目标：AArch64 (ARM64)\n");
#elif defined(__arm__)
    printf("目标：32 位 ARM\n");
#else
    printf("目标：未知架构\n");
#endif

    printf("\n==== 优化 / 构建标记 ====\n");
#if defined(_DEBUG) || defined(DEBUG)
    printf("标记：Debug 宏已定义\n");
#else
#if defined(__OPTIMIZE__)
    printf("标记：开启优化（GCC/Clang Release 特征）\n");
#else
    printf("标记：无优化、无 Debug 宏\n");
#endif
#endif

#if defined(PROFILE)
    printf("标记：Profiling 宏存在\n");
#else
    printf("标记：无 Profiling 宏\n");
#endif

#if defined(__GNUC__)
    printf("\nGCC 信息：%d.%d.%d\n", __GNUC__, __GNUC_MINOR__, __GNUC_PATCHLEVEL__);
#endif

#if defined(_MSC_VER)
    printf("\nMSVC _MSC_VER = %d\n", _MSC_VER);
#endif

    return 0;
}

