#include "si14tp.h"

static const char *TAG = "si14tp";

uint8_t IICReadData;

// -------------------------- 静态辅助函数 --------------------------
/**
 * @brief 向SI14TP指定寄存器写入1字节数据
 * @param reg 寄存器地址
 * @param data 要写入的数据
 * @return esp_err_t ESP_OK: 写入成功；其他: 写入失败
 */
static esp_err_t si14tp_write_reg(uint8_t reg, uint8_t data)
{

    i2c_master_transmit_multi_buffer_info_t buffers[2] = {
        {.write_buffer = &reg, .buffer_size = 1},
        {.write_buffer = &data, .buffer_size = 1},
    };

    esp_err_t err = i2c_master_multi_buffer_transmit(si14tp_handle, buffers, 2, portMAX_DELAY);

    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Write reg 0x%02X (data 0x%02X) failed: %s",
                 reg, data, esp_err_to_name(err));
    }
    return err;
}

/**
 * @brief 从SI14TP指定寄存器读取1字节数据
 * @param reg 寄存器地址
 * @param[out] data 读取到的数据
 * @return esp_err_t ESP_OK: 读取成功；其他: 读取失败
 */
static esp_err_t si14tp_read_reg(uint8_t reg, uint8_t *data)
{
    if (data == NULL)
    {
        ESP_LOGE(TAG, "Read failed: data buffer is NULL");
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t err = i2c_master_transmit_receive(
        si14tp_handle,
        &reg, // 发送寄存器地址
        1,    // 地址长度
        data, // 接收数据缓冲区
        1,    // 数据长度
        portMAX_DELAY);

    if (err != ESP_OK)
    {
        ESP_LOGE(TAG, "Read reg 0x%02X failed: %s",
                 reg, esp_err_to_name(err));
    }
    return err;
}

// -------------------------- 外部接口实现 --------------------------
esp_err_t si14tp_init()
{
    // 1111 1110 ch1 =0 通道一打开
    si14tp_write_reg(Ch_hold1, 0Xfe);

    // 0000 1111 enable software reset enable sleep mode
    // 0000 0111 disable software reset enable sleep mode
    si14tp_write_reg(CTRL2, 0X0f);

    vTaskDelay(pdMS_TO_TICKS(10));
    si14tp_write_reg(CTRL2, 0X07);
    vTaskDelay(pdMS_TO_TICKS(10));
    // 灵敏度设置
    si14tp_write_reg(Sense1, 0X77); // delay_ms(10); //0111 0111 低灵敏度
    si14tp_write_reg(Sense2, 0X77); // delay_ms(10);
    si14tp_write_reg(Sense3, 0X77); // delay_ms(10);
    si14tp_write_reg(Sense4, 0X77); // delay_ms(10);
    si14tp_write_reg(Sense5, 0X77); // delay_ms(10);
    si14tp_write_reg(Sense6, 0X77); // delay_ms(10);

    si14tp_write_reg(CTRL1, 0X1B);

    si14tp_write_reg(Ch_hold1, 0X00); // 1111 1111 保持操作，不感测不校准
    si14tp_write_reg(Ch_hold2, 0x00); // 0011 1111    0x30 -- 0x00

    si14tp_write_reg(Ref_rst1, 0X00); // 0000 0000 禁用参考重置
    si14tp_write_reg(Ref_rst2, 0X00);
    si14tp_write_reg(Cal_hold1, 0X00);
    si14tp_write_reg(Cal_hold2, 0x00);

    vTaskDelay(pdMS_TO_TICKS(40));

    ESP_LOGI(TAG, "si14tp init successful");
    return ESP_OK;
}
void Si14TouchKey_Init(void)
{
    vTaskDelay(pdMS_TO_TICKS(100));
    gpio_set_level(SI14TP_IIC_EN, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
    si14tp_write_reg(CTRL2, 0X0f);
    vTaskDelay(pdMS_TO_TICKS(10));
    //  si14tp_write_reg(CTRL2,   0X07);
    si14tp_write_reg(Sense1, Si12T_Sens_User);
    si14tp_write_reg(Sense2, Si12T_Sens_User);
    si14tp_write_reg(Sense3, Si12T_Sens_User);
    si14tp_write_reg(Sense4, Si12T_Sens_User);
    si14tp_write_reg(Sense5, Si12T_Sens_User);
    si14tp_write_reg(Sense6, Si12T_Sens_User);
    si14tp_write_reg(Sense7, Si12T_Sens_User);
    si14tp_read_reg(0x02, &IICReadData);
    ESP_LOGI(TAG, "SI14TP Sense1 after init: 0x%02X", IICReadData);
    vTaskDelay(pdMS_TO_TICKS(10));

    si14tp_write_reg(CTRL1, 0X38);
    si14tp_write_reg(Ch_hold1, 0x00);
    si14tp_write_reg(Ch_hold2, 0x30);
    si14tp_write_reg(Ref_rst1, 0X00);
    si14tp_write_reg(Ref_rst2, 0X00);

    si14tp_write_reg(Cal_hold1, 0Xff);
    si14tp_write_reg(Cal_hold2, 0x0f);

    //	si14tp_write_reg(CTRL2,   0X07);
    ////  delay_ms(500);
    ////  delay_ms(500);
    ////  delay_ms(500);
    //  delay_ms(500);
    //  delay_ms(200);
    // si14tp_write_reg(CTRL1,   0X03);
    //  si14tp_write_reg(Ref_rst1,   0X00);
    //  si14tp_write_reg(Ref_rst2,   0X00);
    si14tp_write_reg(Ch_hold1, 0Xfe);
    si14tp_write_reg(Ch_hold2, 0X3f);
    //  si14tp_write_reg(CTRL2,   0X07);
    si14tp_write_reg(CTRL2, 0X07);
    vTaskDelay(pdMS_TO_TICKS(40));
    si14tp_write_reg(0x3B, 0Xa5);
    si14tp_write_reg(0x3d, 0X01);
    //
    vTaskDelay(pdMS_TO_TICKS(1));

    gpio_set_level(SI14TP_IIC_EN, 1);
}

void si14tp_gpio_init(void)
{
    // 配置RST引脚
    gpio_config_t rst_conf = {
        .pin_bit_mask = (1ULL << SI14TP_RST_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&rst_conf);

    // 配置RST引脚
    gpio_config_t en_conf = {
        .pin_bit_mask = (1ULL << SI14TP_IIC_EN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&en_conf);
}

/********************************
 * 函数功能：芯片检测
 * 返回值  1：检查失败
 *         0：检查成功
 *********************************/
uint8_t si14tp_check(void)
{
    uint8_t temp;
    si14tp_write_reg(Sense1, 0xAA);

    // si14tp_read_reg(Sense1, &a);

    temp = si14tp_read_reg(Sense1, &temp);
    ESP_LOGI(TAG, "SI14TP Check: read Sense1 = 0x%02X", temp);

    if (temp == 0xAA)
    {
        si14tp_write_reg(Sense1, 0x77);
        return 0;
    }
    return 1;
}

/********************************
 * 函数功能：芯片硬复位
 *
 *********************************/
void si14tp_hard_reset(void)
{
    gpio_set_level(SI14TP_RST_PIN, 0); // rst = 0
    vTaskDelay(pdMS_TO_TICKS(1));
    gpio_set_level(SI14TP_RST_PIN, 1); // rst = 1
    vTaskDelay(pdMS_TO_TICKS(2));
    gpio_set_level(SI14TP_RST_PIN, 0); // rst = 0
    vTaskDelay(pdMS_TO_TICKS(1));
}

void si14tp_enter_sleep(void)
{
    gpio_set_level(SI14TP_IIC_EN, 0);
    // si14tp_write_reg(CTRL1,   0X07);
    vTaskDelay(pdMS_TO_TICKS(200));
    si14tp_write_reg(CTRL2, 0X07);
    si14tp_write_reg(Ref_rst1, 0X00);
    si14tp_write_reg(Ref_rst2, 0X00);
    si14tp_write_reg(Ch_hold1, 0X00);
    si14tp_write_reg(Ch_hold2, 0X30);
    si14tp_write_reg(CTRL2, 0X07);
    // si14tp_write_reg(CTRL1,   0X07);
    si14tp_write_reg(0x3B, 0Xa5);
    si14tp_write_reg(0x3d, 0X01);
    //
    vTaskDelay(pdMS_TO_TICKS(1));
    //  EXTI->IMR |=0x00000008;     //Enable external interrupt
}

/*=================================================================
 读取寄存器output1,2,3数据

            output3           output2          output1
     |     8bit         |    8bit        |   8bit
     | 00   00  00   00 | 00  00  00  00 | 00  00  00  00
     | t12  t11 t10  t9 | t8  t7  t6  t5 | t4  t3  t2  t1

=====================================================================*/

void si14tp_read_output_data(void)
{
    gpio_set_level(SI14TP_IIC_EN, 0); // 使能SI14TP I2C接口，低电平使能

    vTaskDelay(pdMS_TO_TICKS(50));

    si14tp_read_reg(Output1, &data_buf[0]);

    si14tp_read_reg(Output2, &data_buf[1]);

    si14tp_read_reg(Output3, &data_buf[2]);

    si14tp_read_reg(Output4, &data_buf[3]);
    ESP_LOGI(TAG, "SI14TP Output: 0x%02X 0x%02X 0x%02X 0x%02X", data_buf[3], data_buf[2], data_buf[1], data_buf[0]);

    gpio_set_level(SI14TP_IIC_EN, 1); // 失能SI14TP I2C接口
}

/*=================================================================
 读取寄存器output1,2,3数据

            output3           output2          output1
     |     8bit         |    8bit        |   8bit
     | 00   00  00   00 | 00  00  00  00 | 00  00  00  00
     | t12  t11 t10  t9 | t8  t7  t6  t5 | t4  t3  t2  t1

=====================================================================*/

uint32_t si14tp_read_output(void)
{
    uint32_t SI14TCH_data_buf = 0;
    uint8_t data_SI14TCH;

    si14tp_read_reg(Output4, &data_SI14TCH);
    SI14TCH_data_buf |= data_SI14TCH;

    SI14TCH_data_buf = SI14TCH_data_buf << 8;
    si14tp_read_reg(Output3, &data_SI14TCH);
    SI14TCH_data_buf |= data_SI14TCH;

    SI14TCH_data_buf = SI14TCH_data_buf << 8;
    si14tp_read_reg(Output2, &data_SI14TCH);
    SI14TCH_data_buf |= data_SI14TCH;

    SI14TCH_data_buf = SI14TCH_data_buf << 8;
    si14tp_read_reg(Output1, &data_SI14TCH);
    SI14TCH_data_buf |= data_SI14TCH;

    return SI14TCH_data_buf;
}

void Si12T_WaitInit()
{
    uint16_t timeout = 300;
    while (si14tp_read_output() != 0)
    {
        vTaskDelay(pdMS_TO_TICKS(10));
        timeout--;
        if (timeout == 0)
        {
            break;
        }
    }
}