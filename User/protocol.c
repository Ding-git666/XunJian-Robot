#include "protocol.h"
#include "usart.h"
#include "main.h"
#include "relay.h"
#include "servo.h"
#include "sensor.h"
#include <string.h>

// ================= 全局变量定义 =================

// 1. 接收环形缓冲区
static uint8_t rb[256];
static volatile uint16_t head = 0, tail = 0;

// 2. 设备状态记忆
static uint8_t current_dev_status = 0x00;

// 3. Gap 5 解决：接收超时计时器
static uint32_t last_rx_tick = 0; 

// 4. Gap 4 & 摆动逻辑：运动监控变量
static uint8_t is_swing_moving = 0;    // 摆动舵机是否在动
static uint32_t swing_start_time = 0;  // 摆动开始时间

static uint8_t is_resetting = 0;       // 是否正在复位
static uint32_t reset_start_time = 0;  // 复位开始时间

// 5. 【新增】查询延时回复任务变量
static uint8_t  pending_query_sub = 0; // 待回复的查询子类型 (0表示无任务)
static uint32_t query_start_tick = 0;  // 收到查询指令的时间戳

// 帧解析状态机
typedef enum {
    STATE_WAIT_SOF1,
    STATE_WAIT_SOF2,
    STATE_RX_BODY,
    STATE_WAIT_EOF
} RxState_t;

static RxState_t rx_state = STATE_WAIT_SOF1;
static uint8_t rx_frame[FRAME_LEN];
static uint8_t rx_idx = 0;

// ================= 底层通讯部分 =================

extern uint8_t u1_rx_buffer; 

void Protocol_Init(void){
    HAL_UART_Receive_IT(&huart1, &u1_rx_buffer, 1);
}

void Protocol_RxByteCallback(uint8_t b){
    rb[head++] = b;
    if(head == sizeof(rb)) head = 0;
    
    // 刷新接收时间戳 (Gap 5)
    last_rx_tick = HAL_GetTick();
}

static int read_byte(uint8_t *b){
    if(tail == head) return 0;
    *b = rb[tail++];
    if(tail == sizeof(rb)) tail = 0;
    return 1;
}

static void send_bytes(uint8_t *buf, uint16_t len){
    HAL_UART_Transmit(&huart1, buf, len, 100);
}

static uint8_t calc_checksum(uint8_t *data) {
    return data[0]^data[1]^data[2]^data[3]^data[4]^data[5];
}

static void send_frame(uint8_t cmd, uint8_t sub, uint8_t d1, uint8_t d2) {
    uint8_t tx_buf[FRAME_LEN];
    tx_buf[0] = FRAME_HEADER1;
    tx_buf[1] = FRAME_HEADER2;
    tx_buf[2] = cmd;
    tx_buf[3] = sub;
    tx_buf[4] = d1;
    tx_buf[5] = d2;
    tx_buf[6] = calc_checksum(tx_buf);
    tx_buf[7] = FRAME_TAIL;
    send_bytes(tx_buf, FRAME_LEN);
}

// ================= 业务逻辑部分 =================

void Protocol_Send_ResendReq(uint8_t error_type) {
    send_frame(CMD_RESEND_REQ, error_type, 0x00, 0x00);
}

void Protocol_Send_Result(uint8_t status) {
    send_frame(CMD_RESULT_FB, 0x01, status, 0x00);
}

// 处理接收到的完整帧
static void handle_frame(uint8_t *f) {
    uint8_t cmd = f[2];
    uint8_t sub = f[3];
    uint8_t d1  = f[4];
    uint8_t d2  = f[5];

    switch (cmd) {
        // --- 1. 舵机控制 (CMD 0x01) ---
        case CMD_SERVO_CTRL:
            if (sub == 0x01) { 
                if (d1 == 0x01) {
                    Servo_SetAngle_Swing(1); 
                    is_swing_moving = 1;
                    swing_start_time = HAL_GetTick();
                }
            } 
            else if (sub == 0x02) { 
                uint16_t raw_val = ((uint16_t)d1 << 8) | d2;
                int32_t angle = (int32_t)raw_val - 32768;
                if (angle < -135 || angle > 135) {
                    Protocol_Send_ResendReq(0x01); 
                } else {
                    Servo_SetAngle_Horizontal((int16_t)angle);
                }
            }
            break;

        // --- 2. 设备控制 (CMD 0x02) ---
        case CMD_DEVICE_CTRL:
            if (sub > 0x05 || sub == 0) {
                Protocol_Send_ResendReq(0x02); 
            } else {
                Relay_Set(sub, d1);
                if (d1 == 0x01) current_dev_status |= (1 << (sub - 1));
                else current_dev_status &= ~(1 << (sub - 1));
            }
            break;

        // --- 3. 状态查询 (CMD 0x04) ---
        case CMD_STATUS_QUERY:
            // 【核心修改】收到查询后不立即发送，而是记账
            pending_query_sub = sub;        // 记住要查什么 (01=舵机, 02=开关)
            query_start_tick = HAL_GetTick(); // 记住是什么时候收到的
            break;

        // --- 4. 舵机复位 (CMD 0x05) ---
        case CMD_RESET:
            is_resetting = 1;
            reset_start_time = HAL_GetTick();
            if (sub == 0x01 || sub == 0x03) Servo_SetAngle_Swing(0);
            if (sub == 0x02 || sub == 0x03) Servo_SetAngle_Horizontal(0);
            break;
            
        case CMD_RESEND_REQ:
            break;
    }
}

// ================= 主循环处理 =================

void Protocol_Process(void){
    uint8_t byte;
    
    // 1. 接收超时监控 (Gap 5)
    if (rx_state != STATE_WAIT_SOF1) {
        if ((HAL_GetTick() - last_rx_tick) > 10) {
            rx_state = STATE_WAIT_SOF1;
            rx_idx = 0;
        }
    }

    // 2. 环形缓冲区解析
    while (read_byte(&byte)) {
        switch (rx_state) {
            case STATE_WAIT_SOF1:
                if (byte == FRAME_HEADER1) {
                    rx_frame[0] = byte;
                    rx_state = STATE_WAIT_SOF2;
                }
                break;
            case STATE_WAIT_SOF2:
                if (byte == FRAME_HEADER2) {
                    rx_frame[1] = byte;
                    rx_idx = 2;
                    rx_state = STATE_RX_BODY;
                } else {
                    rx_state = STATE_WAIT_SOF1;
                }
                break;
            case STATE_RX_BODY:
                rx_frame[rx_idx++] = byte;
                if (rx_idx >= 7) { 
                    rx_state = STATE_WAIT_EOF;
                }
                break;
            case STATE_WAIT_EOF:
                if (byte == FRAME_TAIL) {
                    rx_frame[7] = byte;
                    if (calc_checksum(rx_frame) == rx_frame[6]) {
                        handle_frame(rx_frame); 
                    }
                }
                rx_state = STATE_WAIT_SOF1; 
                break;
        }
    }
    
    // ============================================
    // 【任务 A】查询延时回复监控 (1秒延时)
    // ============================================
    if (pending_query_sub != 0) {
        // 检查是否过去了 1000ms
        if ((HAL_GetTick() - query_start_tick) > 1000) {
            
            // 时间到！根据之前记住的类型发送数据
            if (pending_query_sub == 0x01) {
                // 延时发送舵机状态
                uint8_t servo_status = is_swing_moving ? 0x01 : 0x00;
                send_frame(CMD_STATUS_QUERY, 0x01, servo_status, 0x00); 
            }
            else if (pending_query_sub == 0x02) {
                // 延时发送开关量状态
                uint8_t dev_state = current_dev_status; 
                uint8_t sen_state = 0;
                if (Sensor_ReadMicroSwitch()) sen_state |= 0x01;
                if (Sensor_ReadReady())       sen_state |= 0x02;
                
                send_frame(CMD_STATUS_QUERY, 0x02, dev_state, sen_state);
            }
            
            // 任务完成，清除标志
            pending_query_sub = 0; 
        }   
    }

    // ============================================
    // 【任务 B】运动监控 (Gap 4)
    // ============================================
    if (is_swing_moving) {
        if (Sensor_CheckThimble()) {
            Servo_SetAngle_Swing(0);
            is_swing_moving = 0;
            Protocol_Send_Result(0x01); 
        }
        else if ((HAL_GetTick() - swing_start_time) > 5000) {
            Servo_SetAngle_Swing(0);
            is_swing_moving = 0;
            Protocol_Send_Result(0x04); 
        }
    }
    
    // ============================================
    // 【任务 C】复位监控
    // ============================================
    if (is_resetting) {
        if ((HAL_GetTick() - reset_start_time) > 1000) {
            is_resetting = 0; 
        }
    }
}
