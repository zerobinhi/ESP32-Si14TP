#include "si14tp.h"

uint8_t data_buf[4] = {0};
uint16_t times = 0;
uint8_t a;
uint8_t flag;

static const char *TAG = "main";

// -------------------------- 全局资源 --------------------------
SemaphoreHandle_t si14tp_semaphore = NULL;     // 触摸中断信号量
i2c_master_bus_handle_t i2c_bus_handle = NULL; // I2C总线句柄
i2c_master_dev_handle_t si14tp_handle = NULL;  // SI14TP设备句柄

// -------------------------- 资源清理函数 --------------------------
static void i2c_master_deinit(void)
{
    if (si14tp_handle != NULL)
    {
        ESP_ERROR_CHECK(i2c_master_bus_rm_device(si14tp_handle));
        si14tp_handle = NULL;
        ESP_LOGI(TAG, "Removed SI14TP I2C device");
    }
    if (i2c_bus_handle != NULL)
    {
        ESP_ERROR_CHECK(i2c_del_master_bus(i2c_bus_handle));
        i2c_bus_handle = NULL;
        ESP_LOGI(TAG, "Deleted I2C master bus");
    }
}

// -------------------------- IRQ中断处理函数 --------------------------
static void IRAM_ATTR si14tp_irq_handler(void *arg)
{
    uint32_t gpio_num = (uint32_t)arg;
    // 仅在IRQ引脚拉低时触发
    if (gpio_num == SI14TP_INT_PIN && gpio_get_level(SI14TP_INT_PIN) == 0)
    {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        // 信号量触发
        if (si14tp_semaphore != NULL)
        {
            xSemaphoreGiveFromISR(si14tp_semaphore, &xHigherPriorityTaskWoken);
        }
        // 若有高优先级任务被唤醒，立即切换
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

// -------------------------- I2C初始化函数 --------------------------
static esp_err_t i2c_master_init(void)
{
    i2c_master_bus_config_t i2c_bus_cfg = {
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .i2c_port = I2C_MASTER_NUM,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .glitch_ignore_cnt = 7,               // 过滤7个时钟周期的毛刺
        .flags.enable_internal_pullup = true, // 启用内部上拉
    };

    // 创建I2C总线
    ESP_RETURN_ON_ERROR(
        i2c_new_master_bus(&i2c_bus_cfg, &i2c_bus_handle),
        TAG, "Create I2C master bus failed");

    // 配置SI14TP从设备
    i2c_device_config_t si14tp_dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = SI14TP_I2C_ADDR,
        .scl_speed_hz = I2C_MASTER_FREQ_HZ,
    };

    // 添加SI14TP设备到I2C总线
    ESP_RETURN_ON_ERROR(
        i2c_master_bus_add_device(i2c_bus_handle, &si14tp_dev_cfg, &si14tp_handle),
        TAG, "Add SI14TP to I2C bus failed");

    ESP_LOGI(TAG, "I2C master init successful (SCL: %d, SDA: %d)",
             I2C_MASTER_SCL_IO, I2C_MASTER_SDA_IO);
    return ESP_OK;
}

// -------------------------- GPIO中断配置函数 --------------------------
static esp_err_t si14tp_irq_init(void)
{
    gpio_config_t irq_gpio_cfg = {
        .pin_bit_mask = (1ULL << SI14TP_INT_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE, // 下降沿触发
    };
    gpio_config(&irq_gpio_cfg);

    // 安装中断服务
    gpio_install_isr_service(0);
    // 添加中断处理函数
    ESP_RETURN_ON_ERROR(
        gpio_isr_handler_add(SI14TP_INT_PIN, si14tp_irq_handler, (void *)SI14TP_INT_PIN),
        TAG, "Add SI14TP IRQ handler failed");

    // 创建二进制信号量
    si14tp_semaphore = xSemaphoreCreateBinary();
    if (si14tp_semaphore == NULL)
    {
        ESP_LOGE(TAG, "Create SI14TP semaphore failed");
        return ESP_ERR_NO_MEM;
    }

    ESP_LOGI(TAG, "SI14TP IRQ init successful (INT pin: %d)", SI14TP_INT_PIN);
    return ESP_OK;
}

void si14tp_task(void *arg)
{
    while (1)
    {
        // 等待触摸中断信号
        if (xSemaphoreTake(si14tp_semaphore, portMAX_DELAY) == pdTRUE)
        {

            vTaskDelay(pdMS_TO_TICKS(1));

            si14tp_read_output_data(); // 读取Output的值

            if ((data_buf[0] & 0x03) != 0)
                flag = 1;
            if (((data_buf[0] >> 2) & 0x03) != 0)
                flag = 2;
            if (((data_buf[0] >> 4) & 0x03) != 0)
                flag = 3;
            if (((data_buf[0] >> 6) & 0x03) != 0)
                flag = 4;

            if ((data_buf[1] & 0x03) != 0)
                flag = 5;
            if (((data_buf[1] >> 2) & 0x03) != 0)
                flag = 6;
            if (((data_buf[1] >> 4) & 0x03) != 0)
                flag = 7;
            if (((data_buf[1] >> 6) & 0x03) != 0)
                flag = 8;

            if ((data_buf[2] & 0x03) != 0)
                flag = 9;
            if (((data_buf[2] >> 2) & 0x03) != 0)
                flag = 10;
            if (((data_buf[2] >> 4) & 0x03) != 0)
                flag = 11;
            if (((data_buf[2] >> 6) & 0x03) != 0)
                flag = 12;

            if ((data_buf[3] & 0x03) != 0)
                flag = 13;
            if (((data_buf[3] >> 2) & 0x03) != 0)
                flag = 14;

            switch (flag)
            {
            case 1:
            {
                flag = 0;
                ESP_LOGI(TAG, "T1 TOUCH \r\n");
                // GPIO_ResetBits(GPIOA, GPIO_Pin_0);
                break;
            }
            case 2:
            {
                flag = 0;
                ESP_LOGI(TAG, "T2 TOUCH \r\n");
                // GPIO_ResetBits(GPIOA, GPIO_Pin_0);
                break;
            }
            case 3:
            {
                flag = 0;
                ESP_LOGI(TAG, "T3 TOUCH \r\n");
                // GPIO_ResetBits(GPIOA, GPIO_Pin_0);
                break;
            }
            case 4:
            {
                flag = 0;
                ESP_LOGI(TAG, "T4 TOUCH \r\n");
                // GPIO_ResetBits(GPIOA, GPIO_Pin_0);
                break;
            }
            case 5:
            {
                flag = 0;
                ESP_LOGI(TAG, "T5 TOUCH \r\n");
                // GPIO_ResetBits(GPIOA, GPIO_Pin_0);
                break;
            }
            case 6:
            {
                flag = 0;
                ESP_LOGI(TAG, "T6 TOUCH \r\n");
                // GPIO_ResetBits(GPIOA, GPIO_Pin_0);
                break;
            }
            case 7:
            {
                flag = 0;
                ESP_LOGI(TAG, "T7 TOUCH \r\n");
                // GPIO_ResetBits(GPIOA, GPIO_Pin_0);
                break;
            }
            case 8:
            {
                flag = 0;
                ESP_LOGI(TAG, "T8 TOUCH \r\n");
                // GPIO_ResetBits(GPIOA, GPIO_Pin_0);
                break;
            }
            case 9:
            {
                flag = 0;
                ESP_LOGI(TAG, "T9 TOUCH  \r\n");
                // GPIO_ResetBits(GPIOA, GPIO_Pin_0);
                break;
            }
            case 10:
            {
                flag = 0;
                ESP_LOGI(TAG, "T10 TOUCH \r\n");
                // GPIO_ResetBits(GPIOA, GPIO_Pin_0);
                break;
            }
            case 11:
            {
                flag = 0;
                ESP_LOGI(TAG, "T11 TOUCH \r\n");
                // GPIO_ResetBits(GPIOA, GPIO_Pin_0);
                break;
            }
            case 12:
            {
                flag = 0;
                ESP_LOGI(TAG, "T12 TOUCH \r\n");
                // GPIO_ResetBits(GPIOA, GPIO_Pin_0);
                break;
            }
            case 13:
            {
                flag = 0;
                ESP_LOGI(TAG, "T13 TOUCH \r\n");
                // GPIO_ResetBits(GPIOA, GPIO_Pin_0);
                break;
            }
            case 14:
            {
                flag = 0;
                ESP_LOGI(TAG, "T14 TOUCH \r\n");
                // GPIO_ResetBits(GPIOA, GPIO_Pin_0);
                break;
            }
            }
        }
    }
}

// -------------------------- 主函数 --------------------------
void app_main(void)
{
    ESP_LOGI(TAG, "Starting SI14TP touch demo...");
    esp_err_t err = ESP_OK;

    // 初始化I2C总线
    err = i2c_master_init();
    if (err != ESP_OK)
    {
        goto app_exit;
    }

    // 初始化SI14TP
    err = si14tp_init(); // 启用接近电极和自动配置
    if (err != ESP_OK)
    {
        goto app_exit;
    }

    // 初始化SI14TP中断
    err = si14tp_irq_init();
    if (err != ESP_OK)
    {
        goto app_exit;
    }

    gpio_set_level(SI14TP_IIC_EN, 0); // 使能SI14TP I2C接口，低电平使能
    vTaskDelay(pdMS_TO_TICKS(500));
    // while (si14tp_check())
    // {
    //     vTaskDelay(pdMS_TO_TICKS(500));
    //     if (times > 5)
    //     {
    //         ESP_LOGI(TAG, "SI14TP not detected after multiple attempts, resetting...");
    //         si14tp_hard_reset();
    //         times = 0;
    //     }
    //     else
    //     {
    //         times++;
    //     }
    // }

    ESP_LOGI(TAG, "SI14TP detected successfully!");

    si14tp_hard_reset();              // 硬复位确保进入正常工作状态
    si14tp_init();                    // 重新初始化配置寄存器
    gpio_set_level(SI14TP_IIC_EN, 1); // 失能SI14TP I2C接口
    ESP_LOGI(TAG, "SI14TP initialization complete, starting touch event handling...");
    gpio_install_isr_service(0);
    gpio_isr_handler_add(SI14TP_INT_PIN, si14tp_irq_handler, (void *)SI14TP_INT_PIN);
    ESP_LOGI(TAG, "SI14TP IRQ handler added, creating touch task...");
    xTaskCreate(si14tp_task, "si14tp_task", 2048, NULL, 10, NULL);
    ESP_LOGI(TAG, "SI14TP touch demo setup complete, waiting for touch events...");

app_exit: // 为什么它默认执行？
    // 清理资源
    i2c_master_deinit();
    if (si14tp_semaphore != NULL)
    {
        vSemaphoreDelete(si14tp_semaphore);
        si14tp_semaphore = NULL;
    }
    ESP_LOGW(TAG, "SI14TP demo exited with error: %s", esp_err_to_name(err));
}
