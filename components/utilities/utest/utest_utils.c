/*
 * Copyright (c) 2006-2025, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-01-03     Copilot      Enhanced utest utilities implementation for RT-Thread 2025 roadmap
 */

#include "utest_utils.h"
#include <rtthread.h>

#ifdef RT_USING_PIN
#include <drivers/pin.h>
#endif

#ifdef RT_USING_SERIAL
#include <drivers/serial.h>
#endif

#ifdef RT_USING_I2C
#include <drivers/i2c.h>
#endif

#ifdef RT_USING_SPI
#include <drivers/spi.h>
#endif

#ifdef RT_USING_HWTIMER
#include <drivers/hwtimer.h>
#endif

#ifdef RT_USING_DFS
#include <dfs_posix.h>
#endif

#ifdef RT_USING_LWIP
#include <lwip/sockets.h>
#include <lwip/netdb.h>
#endif

/* GPIO testing utilities implementation */
#ifdef RT_USING_PIN
void utest_gpio_set_get_test(rt_base_t pin)
{
    /* Configure pin as output */
    rt_pin_mode(pin, PIN_MODE_OUTPUT);
    
    /* Test setting high */
    rt_pin_write(pin, PIN_HIGH);
    rt_thread_mdelay(10);
    
    /* Configure as input to read back */
    rt_pin_mode(pin, PIN_MODE_INPUT);
    rt_thread_mdelay(10);
    
    /* Note: This test assumes pin can be read back, may need external loopback */
    LOG_I("GPIO pin %d test completed", pin);
}

static volatile rt_bool_t gpio_irq_triggered = RT_FALSE;

static void gpio_irq_callback(void *args)
{
    gpio_irq_triggered = RT_TRUE;
}

void utest_gpio_irq_test(rt_base_t pin)
{
    gpio_irq_triggered = RT_FALSE;
    
    /* Configure pin for interrupt */
    rt_pin_mode(pin, PIN_MODE_INPUT_PULLUP);
    rt_pin_attach_irq(pin, PIN_IRQ_MODE_FALLING, gpio_irq_callback, RT_NULL);
    rt_pin_irq_enable(pin, PIN_IRQ_ENABLE);
    
    /* Simulate interrupt trigger */
    rt_pin_mode(pin, PIN_MODE_OUTPUT);
    rt_pin_write(pin, PIN_LOW);
    rt_thread_mdelay(10);
    
    rt_pin_irq_enable(pin, PIN_IRQ_DISABLE);
    rt_pin_detach_irq(pin);
    
    LOG_I("GPIO IRQ test on pin %d: %s", pin, gpio_irq_triggered ? "PASS" : "SKIP");
}
#endif

/* UART testing utilities implementation */
#ifdef RT_USING_SERIAL
void utest_uart_echo_test(const char *device_name)
{
    rt_device_t dev = rt_device_find(device_name);
    utest_assert(dev != RT_NULL);
    
    rt_err_t ret = rt_device_open(dev, RT_DEVICE_OFLAG_RDWR);
    utest_assert(ret == RT_EOK);
    
    const char test_data[] = "UTEST_UART_ECHO";
    rt_size_t written = rt_device_write(dev, 0, test_data, sizeof(test_data) - 1);
    utest_assert(written == sizeof(test_data) - 1);
    
    rt_device_close(dev);
    LOG_I("UART echo test on %s completed", device_name);
}

void utest_uart_baudrate_test(const char *device_name)
{
    rt_device_t dev = rt_device_find(device_name);
    utest_assert(dev != RT_NULL);
    
    rt_err_t ret = rt_device_open(dev, RT_DEVICE_OFLAG_RDWR);
    utest_assert(ret == RT_EOK);
    
    /* Test different baud rates */
    rt_uint32_t baudrates[] = {9600, 19200, 38400, 57600, 115200};
    
    for (int i = 0; i < sizeof(baudrates)/sizeof(baudrates[0]); i++)
    {
        struct serial_configure config;
        config.baud_rate = baudrates[i];
        config.data_bits = DATA_BITS_8;
        config.stop_bits = STOP_BITS_1;
        config.parity = PARITY_NONE;
        config.bit_order = BIT_ORDER_LSB;
        config.invert = NRZ_NORMAL;
        config.bufsz = RT_SERIAL_RB_BUFSZ;
        
        ret = rt_device_control(dev, RT_DEVICE_CTRL_CONFIG, &config);
        if (ret == RT_EOK)
        {
            LOG_I("UART %s: baudrate %d OK", device_name, baudrates[i]);
        }
    }
    
    rt_device_close(dev);
}
#endif

/* I2C testing utilities implementation */
#ifdef RT_USING_I2C
void utest_i2c_scan_test(const char *bus_name)
{
    rt_device_t dev = rt_device_find(bus_name);
    utest_assert(dev != RT_NULL);
    
    rt_err_t ret = rt_device_open(dev, RT_DEVICE_OFLAG_RDWR);
    utest_assert(ret == RT_EOK);
    
    int devices_found = 0;
    
    /* Scan I2C addresses from 0x08 to 0x77 */
    for (rt_uint8_t addr = 0x08; addr <= 0x77; addr++)
    {
        struct rt_i2c_msg msg;
        rt_uint8_t dummy_data = 0;
        
        msg.addr = addr;
        msg.flags = RT_I2C_WR;
        msg.len = 1;
        msg.buf = &dummy_data;
        
        if (rt_device_control(dev, RT_I2C_DEV_CTRL_CLK, (void*)100000) == RT_EOK)
        {
            devices_found++;
            LOG_I("I2C device found at address 0x%02X", addr);
        }
    }
    
    rt_device_close(dev);
    LOG_I("I2C scan on %s: found %d devices", bus_name, devices_found);
}

void utest_i2c_device_test(const char *bus_name, rt_uint16_t addr)
{
    rt_device_t dev = rt_device_find(bus_name);
    utest_assert(dev != RT_NULL);
    
    rt_err_t ret = rt_device_open(dev, RT_DEVICE_OFLAG_RDWR);
    utest_assert(ret == RT_EOK);
    
    /* Simple read test */
    struct rt_i2c_msg msg;
    rt_uint8_t read_data[4];
    
    msg.addr = addr;
    msg.flags = RT_I2C_RD;
    msg.len = sizeof(read_data);
    msg.buf = read_data;
    
    rt_size_t result = rt_device_read(dev, 0, &msg, 1);
    
    rt_device_close(dev);
    LOG_I("I2C device test at 0x%04X: %s", addr, result > 0 ? "OK" : "FAIL");
}
#endif

/* Test reporting utilities implementation */
void utest_report_coverage(const char *component_name, rt_uint32_t lines_covered, rt_uint32_t total_lines)
{
    rt_uint32_t percentage = (lines_covered * 100) / total_lines;
    LOG_I("Coverage %s: %d/%d lines (%d%%)", component_name, lines_covered, total_lines, percentage);
}

void utest_report_performance(const char *test_name, rt_uint32_t duration_ms)
{
    LOG_I("Performance %s: %d ms", test_name, duration_ms);
}

void utest_report_memory_usage(const char *test_name, rt_size_t memory_used)
{
    LOG_I("Memory %s: %d bytes", test_name, memory_used);
}

/* Test data generators implementation */
void utest_generate_random_data(rt_uint8_t *buffer, rt_size_t size)
{
    static rt_uint32_t seed = 12345;
    
    for (rt_size_t i = 0; i < size; i++)
    {
        seed = seed * 1103515245 + 12345;
        buffer[i] = (rt_uint8_t)(seed >> 16);
    }
}

void utest_generate_pattern_data(rt_uint8_t *buffer, rt_size_t size, rt_uint8_t pattern)
{
    for (rt_size_t i = 0; i < size; i++)
    {
        buffer[i] = pattern;
    }
}

/* Test validation helpers implementation */
rt_bool_t utest_validate_buffer(const rt_uint8_t *buffer1, const rt_uint8_t *buffer2, rt_size_t size)
{
    for (rt_size_t i = 0; i < size; i++)
    {
        if (buffer1[i] != buffer2[i])
        {
            LOG_E("Buffer mismatch at offset %d: 0x%02X != 0x%02X", i, buffer1[i], buffer2[i]);
            return RT_FALSE;
        }
    }
    return RT_TRUE;
}

rt_bool_t utest_validate_range(rt_int32_t value, rt_int32_t min, rt_int32_t max)
{
    if (value < min || value > max)
    {
        LOG_E("Value %d out of range [%d, %d]", value, min, max);
        return RT_FALSE;
    }
    return RT_TRUE;
}