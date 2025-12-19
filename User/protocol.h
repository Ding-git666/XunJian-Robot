#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>

// --- 协议常量 ---
#define FRAME_HEADER1       0x55
#define FRAME_HEADER2       0xAA
#define FRAME_TAIL          0xEE
#define FRAME_LEN           8

// --- 功能码 CMD ---
#define CMD_SERVO_CTRL      0x01
#define CMD_DEVICE_CTRL     0x02
#define CMD_RESULT_FB       0x03
#define CMD_STATUS_QUERY    0x04
#define CMD_RESET           0x05
#define CMD_RESEND_REQ      0x06

// --- 函数声明 ---
void Protocol_Init(void);
void Protocol_Process(void);
void Protocol_RxByteCallback(uint8_t b);

// --- 外部调用发送接口 ---
void Protocol_Send_Result(uint8_t status);
void Protocol_Send_ResendReq(uint8_t error_type);

#endif
