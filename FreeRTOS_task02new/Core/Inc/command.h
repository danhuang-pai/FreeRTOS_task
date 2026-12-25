#ifndef COMMAND_H
#define COMMAND_H

#include "main.h"

#define COMMAND_MIN_LENGTH 20//固定帧长度或最小帧长度
#define COMMAND_MAX_LENGTH 128//缓冲区长度

//读索引向前
uint8_t command_AddReadIndef(uint8_t length);
//只读缓冲区内容
uint8_t command_Read(uint8_t i);
//计算未处理的数据长度
uint8_t command_Getlength(void);
//计算剩余空间
uint8_t command_GetRemain(void);
//向缓冲区写入数据
uint8_t command_Write(uint8_t*data,uint8_t length);
//从缓冲区拿数据
uint8_t command_Get(uint8_t*command);
#endif
