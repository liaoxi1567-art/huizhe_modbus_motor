#ifndef MOTOR_H
#define MOTOR_H

#include <modbus/modbus.h>
#include <stdint.h>

/* ---- 返回值 ---- */
#define FFU_OK          1
#define FFU_ERR_PARAM  -1
#define FFU_ERR_RANGE  -2
#define FFU_ERR_MODBUS -3

/* 一个寄存器读写所需的全部信息 */
typedef struct {
    uint16_t addr;    /* 寄存器地址 */
    uint16_t raw;     /* 原始值：写时=要写入的值；读时=读回来的值 */
    float    scale;   /* 换算系数：整数填 1，温度/电压填 10，功率填 100 */
} reg_t;

typedef struct {
    uint16_t sw;          /* 0000H 开关机设定 */
    uint16_t status;      /* 0001H 运行状态 */
    uint16_t error;       /* 0002H 错误代码 */
    uint16_t set_speed;   /* 0003H 转速设置 */
    uint16_t fb_speed;    /* 0004H 转速反馈 */
    float power;          /* 0005H 实时功率 */
    float temp;           /* 0006H 实时温度 */
    float vbus;           /* 0007H 母线电压 */
    uint16_t runtime;     /* 0008H 运行时间 */
    uint16_t auto_start;  /* 0009H 无通讯自启动 */
} ffu_data_t;

/* 通信连接：默认按 9600,N,8,1 打开。成功返回 ctx，失败返回 NULL。 */
modbus_t *ffu_open(const char *dev, int slave);
void ffu_close(modbus_t *ctx);

const char *ffu_strerror(int err);

/* 两个通用函数：成功返回 FFU_OK，失败返回 FFU_ERR_xxx */
int read_reg(modbus_t *ctx, reg_t *r);   /* 读：把结果填进 r->raw */
int write_reg(modbus_t *ctx, reg_t *r);  /* 写：把 r->raw 发给设备 */

/* 取换算后的真实物理值（如温度 576 -> 57.6）。需先 read_reg 成功 */
float reg_value(const reg_t *r);

/* ---- 业务接口：给应用层直接调用 ---- */
int ffu_start(modbus_t *ctx);
int ffu_stop(modbus_t *ctx);
int ffu_set_speed(modbus_t *ctx, int rpm);
int ffu_read_status(modbus_t *ctx, uint16_t *status);
int ffu_read_error(modbus_t *ctx, uint16_t *error);
int ffu_read_speed(modbus_t *ctx, uint16_t *rpm);
int ffu_read_power(modbus_t *ctx, float *power);
int ffu_read_temp(modbus_t *ctx, float *temp);
int ffu_read_vbus(modbus_t *ctx, float *vbus);
int ffu_read_runtime(modbus_t *ctx, uint16_t *hours);
int ffu_read_all(modbus_t *ctx, ffu_data_t *data);

/* ---- 寄存器地址表（来自手册，集中放这一处） ---- */
#define REG_SWITCH     0x0000  /* 开关机   W：1启动 0停止 */
#define REG_STATUS     0x0001  /* 运行状态 R：1运行 0停机 */
#define REG_ERROR      0x0002  /* 错误代码 R：1有故障    */
#define REG_SET_SPEED  0x0003  /* 转速设置 W：400~1950   */
#define REG_FB_SPEED   0x0004  /* 转速反馈 R：RPM        */
#define REG_POWER      0x0005  /* 实时功率 R：scale 100  */
#define REG_TEMP       0x0006  /* 实时温度 R：scale 10   */
#define REG_VBUS       0x0007  /* 母线电压 R：scale 10   */
#define REG_RUNTIME    0x0008  /* 运行时间 R：小时       */

#endif /* MOTOR_H */
