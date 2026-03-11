#include "si14tp.h"

static const char *TAG = "main";

// 全局句柄
SemaphoreHandle_t si14tp_semaphore = NULL;
i2c_master_bus_handle_t i2c_bus_handle = NULL;
i2c_master_dev_handle_t si14tp_handle = NULL;

// -------------------------- 资源清理函数 --------------------------
static void i2c_master_deinit(void)
{
    if (si14tp_handle != NULL)
    {
        i2c_master_bus_rm_device(si14tp_handle);
        si14tp_handle = NULL;
    }
    if (i2c_bus_handle != NULL)
    {
        i2c_del_master_bus(i2c_bus_handle);
        i2c_bus_handle = NULL;
    }
}

// -------------------------- IRQ中断处理函数 --------------------------
static void IRAM_ATTR si14tp_irq_handler(void *arg)
{
    uint32_t gpio_num = (uint32_t)arg;
    if (gpio_num == SI14TP_INT_PIN)
    {
        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        if (si14tp_semaphore != NULL)
        {
            xSemaphoreGiveFromISR(si14tp_semaphore, &xHigherPriorityTaskWoken);
        }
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
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };

    i2c_new_master_bus(&i2c_bus_cfg, &i2c_bus_handle);

    i2c_device_config_t si14tp_dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = SI14TP_I2C_ADDR,
        .scl_speed_hz = I2C_MASTER_FREQ_HZ,
    };

    i2c_master_bus_add_device(i2c_bus_handle, &si14tp_dev_cfg, &si14tp_handle);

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
        .intr_type = GPIO_INTR_NEGEDGE,
    };
    gpio_config(&irq_gpio_cfg);

    gpio_install_isr_service(0);
    gpio_isr_handler_add(SI14TP_INT_PIN, si14tp_irq_handler, (void *)SI14TP_INT_PIN);

    si14tp_semaphore = xSemaphoreCreateBinary();
    return (si14tp_semaphore == NULL) ? ESP_ERR_NO_MEM : ESP_OK;
}

// -------------------------- 触摸任务 --------------------------
void si14tp_task(void *arg)
{
    while (1)
    {
        if (xSemaphoreTake(si14tp_semaphore, portMAX_DELAY))
        {
            // 获取按键并直接打印
            int key = si14tp_get_key();
            if (key > 0)
            {
                ESP_LOGI(TAG, "T%d TOUCH", key);
            }
        }
    }
}

// -------------------------- 主程序入口 --------------------------
void app_main(void)
{
    ESP_LOGI(TAG, "Starting SI14TP touch demo...");
    esp_err_t err;

    // 初始化外设和GPIO
    if ((err = i2c_master_init()) != ESP_OK)
        goto app_exit;
    si14tp_gpio_init();

    // 检测并复位 SI14TP
    uint8_t retry_times = 0;
    while (!si14tp_check())
    {
        vTaskDelay(pdMS_TO_TICKS(500));
        if (++retry_times > 5)
        {
            ESP_LOGW(TAG, "SI14TP not detected, resetting...");
            si14tp_hard_reset();
            retry_times = 0;
        }
    }
    ESP_LOGI(TAG, "SI14TP detected successfully!");

    // 执行最终初始化
    si14tp_hard_reset();
    si14tp_init();

    // 配置中断并启动任务
    if ((err = si14tp_irq_init()) != ESP_OK)
        goto app_exit;
    xTaskCreate(si14tp_task, "si14tp_task", 2048, NULL, 10, NULL);

    return;

app_exit:
    i2c_master_deinit();
    if (si14tp_semaphore)
    {
        vSemaphoreDelete(si14tp_semaphore);
        si14tp_semaphore = NULL;
    }
    ESP_LOGE(TAG, "Demo exited with error: %s", esp_err_to_name(err));
}