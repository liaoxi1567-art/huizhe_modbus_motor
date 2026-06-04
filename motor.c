#include "motor.h"
#include <errno.h>
#include <stddef.h>

/* ============================================================
 * 整个文件只有两个核心函数：read_reg / write_reg
 * 所有寄存器（不管转速、温度还是开关机）都共用它俩
 * ============================================================ */

modbus_t *ffu_open(const char *dev, int slave)
{
    if (dev == NULL || slave <= 0 || slave > 247)
        return NULL;

    modbus_t *ctx = modbus_new_rtu(dev, 9600, 'N', 8, 1);
    if (ctx == NULL)
        return NULL;

    if (modbus_set_slave(ctx, slave) == -1) {
        modbus_free(ctx);
        return NULL;
    }

    modbus_set_response_timeout(ctx, 2, 0);
    modbus_set_byte_timeout(ctx, 0, 500000);

    if (modbus_connect(ctx) == -1) {
        modbus_free(ctx);
        return NULL;
    }

    return ctx;
}

void ffu_close(modbus_t *ctx)
{
    if (ctx == NULL)
        return;

    modbus_close(ctx);
    modbus_free(ctx);
}

const char *ffu_strerror(int err)
{
    switch (err) {
    case FFU_OK:
        return "成功";
    case FFU_ERR_PARAM:
        return "参数错误";
    case FFU_ERR_RANGE:
        return "超出范围";
    case FFU_ERR_MODBUS:
        return modbus_strerror(errno);
    default:
        return "未知错误";
    }
}

/* 读一个寄存器：结果填进 r->raw */
int read_reg(modbus_t *ctx, reg_t *r)
{
    if (ctx == NULL || r == NULL)
        return FFU_ERR_PARAM;

    /* modbus_read_registers 要的是 uint16_t*，正好填到 r->raw */
    int ret = modbus_read_registers(ctx, r->addr, 1, &r->raw);
    return (ret == 1) ? FFU_OK : FFU_ERR_MODBUS;
}

/* 写一个寄存器：把 r->raw 发给设备 */
int write_reg(modbus_t *ctx, reg_t *r)
{
    if (ctx == NULL || r == NULL)
        return FFU_ERR_PARAM;

    int ret = modbus_write_register(ctx, r->addr, r->raw);
    return (ret == 1) ? FFU_OK : FFU_ERR_MODBUS;
}

/* 把原始值按 scale 换算成真实物理量
 * 例：温度 raw=576, scale=10 -> 57.6 */
float reg_value(const reg_t *r)
{
    if (r == NULL || r->scale == 0)
        return 0;

    return r->raw / r->scale;
}

int ffu_start(modbus_t *ctx)
{
    if (ctx == NULL)
        return FFU_ERR_PARAM;

    reg_t r = { REG_SWITCH, 1, 1 };
    return write_reg(ctx, &r);
}

int ffu_stop(modbus_t *ctx)
{
    if (ctx == NULL)
        return FFU_ERR_PARAM;

    reg_t r = { REG_SWITCH, 0, 1 };
    return write_reg(ctx, &r);
}

int ffu_set_speed(modbus_t *ctx, int rpm)
{
    if (ctx == NULL)
        return FFU_ERR_PARAM;

    if (rpm < 400 || rpm > 1950)
        return FFU_ERR_RANGE;

    reg_t r = { REG_SET_SPEED, (uint16_t)rpm, 1 };
    return write_reg(ctx, &r);
}

int ffu_read_status(modbus_t *ctx, uint16_t *status)
{
    if (ctx == NULL || status == NULL)
        return FFU_ERR_PARAM;

    reg_t r = { REG_STATUS, 0, 1 };
    int ret = read_reg(ctx, &r);
    if (ret == FFU_OK)
        *status = r.raw;
    return ret;
}

int ffu_read_error(modbus_t *ctx, uint16_t *error)
{
    if (ctx == NULL || error == NULL)
        return FFU_ERR_PARAM;

    reg_t r = { REG_ERROR, 0, 1 };
    int ret = read_reg(ctx, &r);
    if (ret == FFU_OK)
        *error = r.raw;
    return ret;
}

int ffu_read_speed(modbus_t *ctx, uint16_t *rpm)
{
    if (ctx == NULL || rpm == NULL)
        return FFU_ERR_PARAM;

    reg_t r = { REG_FB_SPEED, 0, 1 };
    int ret = read_reg(ctx, &r);
    if (ret == FFU_OK)
        *rpm = r.raw;
    return ret;
}

int ffu_read_power(modbus_t *ctx, float *power)
{
    if (ctx == NULL || power == NULL)
        return FFU_ERR_PARAM;

    reg_t r = { REG_POWER, 0, 100 };
    int ret = read_reg(ctx, &r);
    if (ret == FFU_OK)
        *power = reg_value(&r);
    return ret;
}

int ffu_read_temp(modbus_t *ctx, float *temp)
{
    if (ctx == NULL || temp == NULL)
        return FFU_ERR_PARAM;

    reg_t r = { REG_TEMP, 0, 10 };
    int ret = read_reg(ctx, &r);
    if (ret == FFU_OK)
        *temp = reg_value(&r);
    return ret;
}

int ffu_read_vbus(modbus_t *ctx, float *vbus)
{
    if (ctx == NULL || vbus == NULL)
        return FFU_ERR_PARAM;

    reg_t r = { REG_VBUS, 0, 10 };
    int ret = read_reg(ctx, &r);
    if (ret == FFU_OK)
        *vbus = reg_value(&r);
    return ret;
}

int ffu_read_runtime(modbus_t *ctx, uint16_t *hours)
{
    if (ctx == NULL || hours == NULL)
        return FFU_ERR_PARAM;

    reg_t r = { REG_RUNTIME, 0, 1 };
    int ret = read_reg(ctx, &r);
    if (ret == FFU_OK)
        *hours = r.raw;
    return ret;
}

int ffu_read_all(modbus_t *ctx, ffu_data_t *data)
{
    uint16_t regs[10] = {0};

    if (ctx == NULL || data == NULL)
        return FFU_ERR_PARAM;

    int ret = modbus_read_registers(ctx, REG_SWITCH, 10, regs);
    if (ret != 10)
        return FFU_ERR_MODBUS;

    data->sw = regs[0];
    data->status = regs[1];
    data->error = regs[2];
    data->set_speed = regs[3];
    data->fb_speed = regs[4];
    data->power = regs[5] / 100.0f;
    data->temp = regs[6] / 10.0f;
    data->vbus = regs[7] / 10.0f;
    data->runtime = regs[8];
    data->auto_start = regs[9];

    return FFU_OK;
}
