/*
 * 智能门禁控制终端 —— 主程序（单个编译单元）
 *
 * 为便于阅读，代码分两段存放，按顺序展开后等价于一个完整的 main.c：
 *   main.h            配色宏、样式工具、时间同步、全部事件回调
 *   main_screens.inc  8 个屏幕的构建函数 + 定时器 + main()
 *
 * 想恢复成单文件，在工程目录执行：
 *   cat app/main.h app/main_screens.inc > app/main.c
 */
#include "main.h"
#include "main_screens.inc"
