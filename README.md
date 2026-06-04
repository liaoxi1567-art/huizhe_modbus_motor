# Huizhe Modbus Motor

FFU controller demo and small C wrapper library based on libmodbus.

## Build

Install or provide libmodbus, then adjust `LIBMODBUS_PREFIX` in `Makefile` if needed.

```sh
make
```

## Run

```sh
./main
./main /dev/ttyUSB0
```

Default communication settings:

- Modbus RTU
- 9600,N,8,1
- slave address 1

## Library API

Open and close:

```c
modbus_t *ctx = ffu_open("/dev/ttyUSB0", 1);
ffu_close(ctx);
```

Control:

```c
ffu_start(ctx);
ffu_stop(ctx);
ffu_set_speed(ctx, 900);
```

Read all values:

```c
ffu_data_t data;
if (ffu_read_all(ctx, &data) == FFU_OK) {
    printf("speed=%u temp=%.1f vbus=%.1f\n",
           data.fb_speed, data.temp, data.vbus);
}
```
