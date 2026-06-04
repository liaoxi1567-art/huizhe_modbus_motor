#include <stdio.h>
#include <unistd.h>
#include "motor.h"

#define DEV   "/dev/ttyUSB0"
#define SLAVE 1

/* 打印菜单 */
static void show_menu(void)
{
    printf("\n===== 电机控制 =====\n");
    printf("1. 启动\n");
    printf("2. 停止\n");
    printf("3. 设置转速\n");
    printf("4. 读状态/转速/温度/电压\n");
    printf("0. 退出\n");
    printf("请选择: ");
}

static void print_error(const char *action, int err)
{
    printf("%s失败: %s\n", action, ffu_strerror(err));
}

int main(int argc, char *argv[])
{
    const char *dev = (argc >= 2) ? argv[1] : DEV;

    modbus_t *ctx = ffu_open(dev, SLAVE);
    if (ctx == NULL) {
        fprintf(stderr, "连接失败\n");
        return 1;
    }

    /* ---- 主循环 ---- */
    while (1) {
        show_menu();

        int choice;
        int ok = scanf("%d", &choice);
        if (ok != 1) {                   /* 没读到数字 */
            printf("请输入数字\n");
            while (getchar() != '\n')    /* 清掉残留字符 */
                ;
            continue;
        }

        if (choice == 0) {
            printf("退出\n");
            break;
        }

        if (choice == 1) {
            int ret = ffu_start(ctx);
            if (ret == 1)
                printf("已启动\n");
            else
                print_error("启动", ret);

        } else if (choice == 2) {
            int ret = ffu_stop(ctx);
            if (ret == 1)
                printf("已停止\n");
            else
                print_error("停止", ret);

        } else if (choice == 3) {
            /* 设转速：先问用户要多少转 */
            printf("输入转速(400-1950): ");
            int rpm;
            int ok2 = scanf("%d", &rpm);
            if (ok2 != 1) {
                printf("输入无效\n");
                while (getchar() != '\n')
                    ;
                continue;
            }
            int ret = ffu_set_speed(ctx, rpm);
            if (ret == 1)
                printf("已设转速 %d RPM\n", rpm);
            else
                print_error("设置", ret);

        } else if (choice == 4) {
            ffu_data_t data;
            int ret = ffu_read_all(ctx, &data);
            if (ret == 1) {
                printf("状态: %s\n", data.status ? "运行中" : "停机");
                printf("错误代码: %u\n", data.error);
                printf("设定转速: %u RPM\n", data.set_speed);
                printf("反馈转速: %u RPM\n", data.fb_speed);
                printf("功率: %.2f\n", data.power);
                printf("温度: %.1f C\n", data.temp);
                printf("母线电压: %.1f V\n", data.vbus);
                printf("运行时间: %u h\n", data.runtime);
                printf("无通讯自启动: %u\n", data.auto_start);
            } else {
                print_error("读取状态", ret);
            }

        } else {
            printf("无效选择\n");
        }
    }

    /* ---- 收尾 ---- */
    ffu_close(ctx);
    return 0;
}
