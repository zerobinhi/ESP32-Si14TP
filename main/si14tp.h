#ifndef SI14TP_H
#define SI14TP_H

#include <esp_log.h>
#include <esp_err.h>
#include <esp_check.h>
#include <stdint.h>
#include <driver/gpio.h>
#include <driver/i2c_master.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <freertos/task.h>

#define SI14TP_IIC_EN 22
#define SI14TP_RST_PIN 21
#define SI14TP_INT_PIN 20

#define I2C_MASTER_NUM I2C_NUM_0            // I2C端口号
#define I2C_MASTER_SCL_IO 18                // SCL引脚
#define I2C_MASTER_SDA_IO 19                // SDA引脚
#define I2C_MASTER_FREQ_HZ 100000           // I2C频率
#define SI14TP_I2C_ADDR SI14TP_DEFAULT_ADDR // SI14TP地址
#define SI14TP_DEFAULT_ADDR 0x68            // 7-bit地址，实际I2C地址为0xD0/0xD1（写/读）

#define Sense1 0x02   // channel 2 and 1  灵敏度控制寄存器
#define Sense2 0x03   // channel 4 and 3
#define Sense3 0x04   // channel 6 and 5
#define Sense4 0x05   // channel 8 and 7
#define Sense5 0x06   // channel 10 and 9
#define Sense6 0x07   // channel 12 and 11
#define Sense7 0x22   // channel 14 and 13  新增
#define CTRL1 0x08    // 通用控制寄存器1
#define CTRL2 0x09    // 通用控制寄存器2
#define Ref_rst1 0x0A // 通道参考复位控制寄存器
#define Ref_rst2 0x0B
#define Ch_hold1 0x0C // 通道感应控制寄存器
#define Ch_hold2 0x0D
#define Cal_hold1 0x0E // 通道校准控制寄存器
#define Cal_hold2 0x0F
#define Output1 0x10 // channel 1 , 2 , 3 , 4
#define Output2 0x11 // channel 5 , 6 , 7 , 8
#define Output3 0x12 // channel 9 , 10 , 11 , 12
#define Output4 0x13 // 新增 channel 13 , 14

#define Si12T_Sens_User 0x99

// -------------------------- 外部变量声明 --------------------------
extern i2c_master_dev_handle_t si14tp_handle;
extern uint8_t data_buf[4];
// -------------------------- 函数接口 --------------------------
esp_err_t si14tp_init();
void Si14TouchKey_Init(void);
void si14tp_gpio_init(void);
uint8_t si14tp_check(void);
void si14tp_hard_reset(void);
void si14tp_enter_sleep(void);
void si14tp_read_output_data(void);
uint32_t si14tp_read_output(void);
void Si12T_WaitInit();

#endif // SI14TP_H
