# 操作系统核心机制模拟

本项目使用 C++ 实现操作系统中的进程调度、作业调度、页面置换和文件管理模拟，包含源代码与部分运行结果。

## 项目内容

| 文件 | 说明 |
|---|---|
| `experiment1_process_scheduling.cpp` | 进程调度模拟，包含 FCFS、SJF、HRN、动态优先级和时间片轮转等算法 |
| `job_scheduling.cpp` | 作业调度模拟，包含多道程序 FCFS 和抢占式优先级调度 |
| `experiment4_memory_management.cpp` | 内存管理与页面置换模拟，对比 OPT、LRU、FIFO、LFU 的缺页情况 |
| `experiment5_file_management.cpp` | 多用户文件管理模拟，包含文件目录、权限控制和打开文件表等功能 |
| `experiment4_result.txt` | 页面置换算法运行结果 |
| `result.txt` | 作业调度运行结果 |

## 编译运行

以 `experiment1_process_scheduling.cpp` 为例：

```bash
g++ experiment1_process_scheduling.cpp -o process_scheduling
./process_scheduling
