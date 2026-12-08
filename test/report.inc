// Copyright 2018-2019 Espressif Systems (Shanghai) PTE LTD
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#pragma once

#include <stdio.h>
#include <freertos/FreeRTOS.h>

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
#define dsp_ENTER_CRITICAL      portSET_INTERRUPT_MASK_FROM_ISR
#define dsp_EXIT_CRITICAL       portCLEAR_INTERRUPT_MASK_FROM_ISR
#else
#define dsp_ENTER_CRITICAL      portENTER_CRITICAL_NESTED
#define dsp_EXIT_CRITICAL       portEXIT_CRITICAL_NESTED
#endif

/**
 * This file contains helper functions and macros used to generate
 * the benchmarks table in test_dsp.c.
 */
#ifdef USE_FULL_REPORT

static char report_space_str[] = "                                                            ";
static char report_line_str[] = "------------------------------------------------------------";
static char report_double_line_str[] = "============================================================";

#define REPORT_COL1_WIDTH 58
#define REPORT_COL2_WIDTH 10
#define REPORT_COL3_WIDTH 10

static void report_text_line_2col(const char *col1, const char *col2)
{
    printf("| %-*.*s| %-*.*s|\n",
           REPORT_COL1_WIDTH - 1, REPORT_COL1_WIDTH - 1, col1,
           REPORT_COL2_WIDTH + REPORT_COL3_WIDTH, REPORT_COL2_WIDTH + REPORT_COL3_WIDTH, col2);
}
static void report_text_line(const char *col1, const char *col2, const char *col3)
{
    printf("| %-*.*s| %-*.*s| %-*.*s|\n",
           REPORT_COL1_WIDTH - 1, REPORT_COL1_WIDTH - 1, col1,
           REPORT_COL2_WIDTH - 1, REPORT_COL2_WIDTH - 1, col2,
           REPORT_COL3_WIDTH - 1, REPORT_COL3_WIDTH - 1, col3);
}

static void report_value_line(const char *col1, uint32_t col2, uint32_t col3)
{
    printf("| %-*.*s|%*"PRIu32" |%*"PRIu32" |\n",
           REPORT_COL1_WIDTH - 1, REPORT_COL1_WIDTH - 1, col1,
           REPORT_COL2_WIDTH - 1, col2,
           REPORT_COL3_WIDTH - 1, col3);
}

static void report_separator(const char *fill)
{
    printf("+%.*s+%.*s+%.*s+\n",
           REPORT_COL1_WIDTH, fill,
           REPORT_COL2_WIDTH, fill,
           REPORT_COL3_WIDTH, fill);
}
#endif // USE_FULL_REPORT

/* Two copies of a call are different instructions. The measured copy can
 * miss the flash instruction cache even after a separate warmup call.
 * Run the same call site twice and keep the second sample. The volatile
 * bound stops the compiler from unrolling the loop back into two copies.
 * Keep the first (warmup) iteration outside the critical section so targets
 * that lazily migrate tasks for coprocessor access (e.g. ESP32-S31 PIE on
 * core 1) can reschedule before entering the critical section. */
#define REPORT_TIMED_CALL(func, ...) \
    ({ \
        uint32_t _rpt_cycles = 0; \
        volatile int _rpt_n = 2; \
        int _rpt_i; \
        for (_rpt_i = 0; _rpt_i < _rpt_n; _rpt_i++) { \
            unsigned _rpt_lvl = 0; \
            if (_rpt_i > 0) { \
                _rpt_lvl = dsp_ENTER_CRITICAL(); \
            } \
            uint32_t _rpt_start = dsp_get_cpu_cycle_count(); \
            func(__VA_ARGS__); \
            _rpt_cycles = dsp_get_cpu_cycle_count() - _rpt_start; \
            if (_rpt_i > 0) { \
                dsp_EXIT_CRITICAL(_rpt_lvl); \
            } \
        } \
        _rpt_cycles; \
    })

#define REPORT_BENCHMARK(title, func1, func2, ...) \
    do { \
        uint32_t func1_cycles = REPORT_TIMED_CALL(func1, __VA_ARGS__); \
        uint32_t func2_cycles = REPORT_TIMED_CALL(func2, __VA_ARGS__); \
        report_value_line(title, func1_cycles, func2_cycles); \
        report_separator(report_line_str); \
    } while(0);

#define REPORT_SECTION(title) \
    do { \
        report_text_line(report_space_str, report_space_str, report_space_str); \
        report_separator(report_line_str); \
        report_text_line(title, report_space_str, report_space_str); \
        report_separator(report_line_str); \
    } while(0);


#define REPORT_HEADER_ESP32() \
    do { \
        report_separator(report_line_str); \
        report_text_line_2col("Function name and arguments", "CPU cycles"); \
        report_separator(report_line_str); \
        report_text_line(report_space_str, "ESP32", "ANSI C"); \
        report_separator(report_double_line_str); \
    } while(0);

#define REPORT_HEADER_ESP32S3() \
    do { \
        report_separator(report_line_str); \
        report_text_line_2col("Function name and arguments", "CPU cycles"); \
        report_separator(report_line_str); \
        report_text_line(report_space_str, "ESP32S3", "ANSI C"); \
        report_separator(report_double_line_str); \
    } while(0);

#define REPORT_HEADER_ESP32P4() \
    do { \
        report_separator(report_line_str); \
        report_text_line_2col("Function name and arguments", "CPU cycles"); \
        report_separator(report_line_str); \
        report_text_line(report_space_str, "ESP32P4", "ANSI C"); \
        report_separator(report_double_line_str); \
    } while(0);

#define REPORT_HEADER_ESP32S31() \
    do { \
        report_separator(report_line_str); \
        report_text_line_2col("Function name and arguments", "CPU cycles"); \
        report_separator(report_line_str); \
        report_text_line(report_space_str, "ESP32S31", "ANSI C"); \
        report_separator(report_double_line_str); \
    } while(0);

#define REPORT_SECTION_NAME(title) \
    do { \
        printf("%s\n", title);\
    } while(0);

#define REPORT_BENCHMARK_CSV(title, func1, func2, ...) \
    do { \
        uint32_t func1_cycles = REPORT_TIMED_CALL(func1, __VA_ARGS__); \
        uint32_t func2_cycles = REPORT_TIMED_CALL(func2, __VA_ARGS__); \
        printf("%s, %"PRIu32", %"PRIu32", %"PRIu32", %"PRIu32"\n", title, func1_cycles, func2_cycles, compiler_opt, chip_id); \
    } while(0);
