#ifndef WORKER_PROCESS_H
#define WORKER_PROCESS_H

// 工作子进程入口函数，用来统计文本文件的行数、单词数、字符数和字节数。
// argc 和 argv 是主进程传入的启动参数，argv[2] 是通信服务名，argv[3] 是文件路径。
int runWorkerProcess(int argc, char *argv[]);

#endif // WORKER_PROCESS_H
