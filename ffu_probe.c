#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <modbus/modbus.h>

#define DEFAULT_DEV "/dev/ttyUSB0"
#define DEFAULT_SLAVE 1

int main(int argc, char **argv)
{
    const char *dev = (argc >= 2) ? argv[1] : DEFAULT_DEV;
    int slave = (argc >= 3) ? atoi(argv[2]) : DEFAULT_SLAVE;
    uint16_t regs[10] = {0};

    printf("dev=%s slave=%d serial=9600,N,8,1\n", dev, slave);

    modbus_t *ctx = modbus_new_rtu(dev, 9600, 'N', 8, 1);
    if (ctx == NULL) {
        fprintf(stderr, "modbus_new_rtu failed: %s\n", modbus_strerror(errno));
        return 1;
    }

    modbus_set_slave(ctx, slave);
    modbus_set_debug(ctx, TRUE);

    struct timeval response_timeout;
    response_timeout.tv_sec = 2;
    response_timeout.tv_usec = 0;
    modbus_set_response_timeout(ctx, response_timeout.tv_sec, response_timeout.tv_usec);

    struct timeval byte_timeout;
    byte_timeout.tv_sec = 0;
    byte_timeout.tv_usec = 500000;
    modbus_set_byte_timeout(ctx, byte_timeout.tv_sec, byte_timeout.tv_usec);

    if (modbus_connect(ctx) == -1) {
        fprintf(stderr, "modbus_connect failed: %s\n", modbus_strerror(errno));
        modbus_free(ctx);
        return 1;
    }

    printf("read holding registers: addr=0000H count=10 func=03H\n");
    int ret = modbus_read_registers(ctx, 0x0000, 10, regs);
    if (ret == -1) {
        fprintf(stderr, "read failed: %s\n", modbus_strerror(errno));
        modbus_close(ctx);
        modbus_free(ctx);
        return 2;
    }

    printf("read ok: %d registers\n", ret);
    printf("0000 switch       = %u\n", regs[0]);
    printf("0001 status       = %u\n", regs[1]);
    printf("0002 error        = %u\n", regs[2]);
    printf("0003 set_speed    = %u RPM\n", regs[3]);
    printf("0004 fb_speed     = %u RPM\n", regs[4]);
    printf("0005 power        = %.2f\n", regs[5] / 100.0f);
    printf("0006 temp         = %.1f C\n", regs[6] / 10.0f);
    printf("0007 vbus         = %.1f V\n", regs[7] / 10.0f);
    printf("0008 runtime      = %u h\n", regs[8]);
    printf("0009 auto_start   = %u\n", regs[9]);

    modbus_close(ctx);
    modbus_free(ctx);
    return 0;
}
