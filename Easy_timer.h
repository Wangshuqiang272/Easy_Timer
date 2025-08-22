/*
 * Project: Easy_timer
 * Module: Easy Timer Module
 * File: Easy_timer.h
 * Created Date: 2025-08-13 12:45:43
 * Author: wangshuqiang
 * Description: To develop a timer handler frame for embedded development
 * -----
 * todo: modified
 * -----
 */
#ifndef EASY_TIMER_H
#define EASY_TIMER_H

/* ======================================================================================
 * includes
 */
#include "stddef.h"
#include "stdint.h"
#include "stdbool.h"
/* ======================================================================================
 * extern
 */

/* ======================================================================================
 * macros
 */

// 易定时定时时基，单位毫秒
#define EASY_TIMER_TIME_BASE_MS 1
// 平台自定义动态分配控件
#define ET_MALLOC(x) malloc(x)
#define ET_FREE(x)   free(x)
#define ET_CRITICALSECTION_ENTER()
#define ET_CRITICALSECTION_EXIT()

#define TRANS_PERIOD_SECOND(x)     (x * 1000 / EASY_TIMER_TIME_BASE_MS)
#define TRANS_PERIOD_MILESECOND(x) (x / EASY_TIMER_TIME_BASE_MS)
/* ======================================================================================
 * types
 */

typedef void (*timer_callback_t)(void);

typedef struct et_node {
    uint32_t         period;
    timer_callback_t func;
    uint64_t         next_ready_tick;
    struct et_node*  next;
    struct et_node*  pre;
} et_node_t;

typedef enum {
    ERROR_NONE,
    PARAM_PERIOD_NEGATIVE,
    PARAM_FUNCTION_NULL,
    ERROR_MAX,
} error_e;

typedef void* event_handler;
/* ======================================================================================
 * declaration
 */

void et_interrupt_handler(void);

/**
 * @brief easy timer框架处理
 *
 */
void et_event_handler(void);

event_handler et_event_create(uint32_t period, timer_callback_t func);

bool et_event_del(event_handler event);

/* ======================================================================================
 * extern
 */
#endif  // EASY_TIMER_H