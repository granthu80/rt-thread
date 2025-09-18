/*
 * Copyright (c) 2006-2025, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2025-01-03     Copilot      Enhanced utest utilities for RT-Thread 2025 roadmap
 */

#ifndef __UTEST_UTILS_H__
#define __UTEST_UTILS_H__

#include <rtthread.h>
#include <utest.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Enhanced test utilities for RT-Thread 2025 roadmap
 * 
 * These utilities provide additional testing capabilities including:
 * - Performance benchmarking
 * - Memory leak detection  
 * - Driver testing helpers
 * - Component testing utilities
 */

/* Performance testing macros */
#define UTEST_PERF_START() \
    rt_tick_t __perf_start = rt_tick_get();

#define UTEST_PERF_END(expected_max_ms) \
    do { \
        rt_tick_t __perf_end = rt_tick_get(); \
        rt_tick_t __perf_diff = __perf_end - __perf_start; \
        rt_uint32_t __perf_ms = __perf_diff * 1000 / RT_TICK_PER_SECOND; \
        LOG_I("Performance: %u ms", __perf_ms); \
        utest_assert(__perf_ms <= (expected_max_ms)); \
    } while(0)

/* Memory testing utilities */
#ifdef RT_USING_HEAP
#define UTEST_MEM_START() \
    rt_size_t __mem_start = rt_memory_info(RT_NULL, RT_NULL, RT_NULL);

#define UTEST_MEM_END() \
    do { \
        rt_size_t __mem_end = rt_memory_info(RT_NULL, RT_NULL, RT_NULL); \
        if (__mem_end != __mem_start) { \
            LOG_W("Memory leak detected: %d bytes", __mem_start - __mem_end); \
        } \
        utest_assert(__mem_end == __mem_start); \
    } while(0)
#else
#define UTEST_MEM_START()
#define UTEST_MEM_END()
#endif

/* Driver testing utilities */
#define UTEST_DRIVER_TEST(device_name, test_func) \
    do { \
        rt_device_t dev = rt_device_find(device_name); \
        utest_assert(dev != RT_NULL); \
        utest_assert(rt_device_open(dev, RT_DEVICE_OFLAG_RDWR) == RT_EOK); \
        test_func(dev); \
        rt_device_close(dev); \
    } while(0)

/* GPIO testing utilities */
#ifdef RT_USING_PIN
void utest_gpio_set_get_test(rt_base_t pin);
void utest_gpio_irq_test(rt_base_t pin);
#endif

/* UART testing utilities */
#ifdef RT_USING_SERIAL
void utest_uart_echo_test(const char *device_name);
void utest_uart_baudrate_test(const char *device_name);
#endif

/* I2C testing utilities */
#ifdef RT_USING_I2C
void utest_i2c_scan_test(const char *bus_name);
void utest_i2c_device_test(const char *bus_name, rt_uint16_t addr);
#endif

/* SPI testing utilities */
#ifdef RT_USING_SPI
void utest_spi_loopback_test(const char *device_name);
void utest_spi_speed_test(const char *device_name);
#endif

/* Timer testing utilities */
#ifdef RT_USING_HWTIMER
void utest_timer_accuracy_test(const char *device_name);
void utest_timer_callback_test(const char *device_name);
#endif

/* Component testing utilities */
#ifdef RT_USING_DFS
void utest_dfs_mount_test(const char *device_name, const char *path);
void utest_dfs_file_ops_test(const char *path);
#endif

#ifdef RT_USING_LWIP
void utest_network_ping_test(const char *target_ip);
void utest_network_socket_test(void);
#endif

/* Test reporting utilities */
void utest_report_coverage(const char *component_name, rt_uint32_t lines_covered, rt_uint32_t total_lines);
void utest_report_performance(const char *test_name, rt_uint32_t duration_ms);
void utest_report_memory_usage(const char *test_name, rt_size_t memory_used);

/* Test data generators */
void utest_generate_random_data(rt_uint8_t *buffer, rt_size_t size);
void utest_generate_pattern_data(rt_uint8_t *buffer, rt_size_t size, rt_uint8_t pattern);

/* Test validation helpers */
rt_bool_t utest_validate_buffer(const rt_uint8_t *buffer1, const rt_uint8_t *buffer2, rt_size_t size);
rt_bool_t utest_validate_range(rt_int32_t value, rt_int32_t min, rt_int32_t max);

#ifdef __cplusplus
}
#endif

#endif /* __UTEST_UTILS_H__ */