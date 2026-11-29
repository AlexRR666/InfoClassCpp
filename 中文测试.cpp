#include <stdio.h>
#include <stdlib.h>
#include <locale.h>

int main()
{
    system("chcp 936 > nul");   // 切控制台到 GBK，Windows 专用
    // 或者 system("chcp 65001 > nul"); // UTF-8
    setlocale(LC_ALL, "chs");
    printf("中文测试\n");
    return 0;
}

