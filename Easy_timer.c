/*
 * Project: Easy_timer
 * Module: East_timer module
 * File: Easy_timer.c
 * Created Date: 2025-08-13 12:45:47
 * Author: wangshuqiang
 * Description: To develop a timer handler frame for embedded development
 * -----
 * todo: modified
 * -----
 */

/* ======================================================================================
 * log
 */
#define LOG_ENABLE_DEBUG (1)

/* ======================================================================================
 * includes
 */
#include "Easy_timer.h"

/* ======================================================================================
 * macros
 */

/* ======================================================================================
 * types
 */

/* ======================================================================================
 * declaration
 */

/* ======================================================================================
 * globals
 */
static uint64_t   g_et_count_tick      = 0;  // 易定时框架
static et_node_t* g_et_link_list       = NULL;
static uint64_t   g_et_next_event_tick = 0;
/* ======================================================================================
 * helper
 */

/* ======================================================================================
 * private implementation
 */

/**
 * @brief 判断易定时框架是否满足运行条件
 *
 * 条件1：配置的框架时基必须大于等于0
 *
 * @return uint8_t
 */
static uint8_t is_et_activated(void) {
    // 判断定时时基是否小于等于0。为真时框架不启动
    if (EASY_TIMER_TIME_BASE_MS <= 0) {
        return false;
    }
    return true;
}

static et_node_t* et_link_create_dynamically(void) {
    if (NULL != g_et_link_list) {
        return NULL;
    }

    et_node_t* phead = (et_node_t*)ET_MALLOC(sizeof(et_node_t));
    if (NULL == phead) {
        // TODO 错误日志报警
        return NULL;
    }

    phead->func            = NULL;
    phead->next            = NULL;
    phead->pre             = NULL;
    phead->next_ready_tick = 0;
    phead->period          = 0;

    return phead;
}

static bool et_link_insert_dynamically(et_node_t* node_item) {
    if (NULL == node_item || (NULL == g_et_link_list)) {
        return false;
    }

    // 插入时按照next_period进行升序排序并插入
    et_node_t* phead = g_et_link_list;

    // 找到对应位置的前驱节点进行插入
    while (phead->next) {
        if (phead->next->next_ready_tick > node_item->next_ready_tick) {
            break;
        }

        phead = phead->next;
    }

    // 节点插入操作
    node_item->next = phead->next;
    node_item->pre  = phead;
    if (phead->next) {
        phead->next->pre = node_item;
    }
    phead->next = node_item;

    // 更新下一次处理时间
    if (node_item->next_ready_tick < g_et_next_event_tick || g_et_next_event_tick == 0)
        g_et_next_event_tick = node_item->next_ready_tick;

    return true;
}

static et_node_t* get_ready_event_node(void) {
    et_node_t* phead = g_et_link_list->next;
    if (NULL == phead) {
        return NULL;
    }

    if (phead->next_ready_tick <= et_get_count_tick()) {
        return phead;
    }
    return NULL;
}

static uint64_t et_get_count_tick(void) {
    return g_et_count_tick;
}

static void et_event_node_remove(et_node_t* node) {
    if (NULL == node || node == g_et_link_list) return;

    // 移除节点
    if (NULL == node->next) {
        node->pre->next = NULL;
        node->pre       = NULL;
    }

    node->pre->next = node->next;
    node->next->pre = node->pre;
    node->next = node->pre = NULL;
}

static void et_event_node_link_update(et_node_t* node) {
    if (NULL == node) return;

    et_node_t* phead = node;
    // 从链表中移除该节点
    et_event_node_remove(phead);

    // 重新插入节点
    et_link_insert_dynamically(phead);
}

static bool et_event_next_ready_tick_update(et_node_t* node) {
    if (NULL == node) return false;

    // 更新事件触发时间
    node->next_ready_tick = node->period + et_get_count_tick();

    // 更新事件节点位置
    et_event_node_link_update(node);
    return true;
}
/* ======================================================================================
 * implementation
 */

/**
 * @brief 易定时框架中断处理
 *
 */
void et_interrupt_handler(void) {
    ET_CRITICALSECTION_ENTER();
    g_et_count_tick++;
    ET_CRITICALSECTION_EXIT();
}

void et_event_handler(void) {
    if (false == is_et_activated() || (NULL == g_et_link_list)) {
        return;
    }

    // 最先开始的事件事件都没有到达，不进行处理
    if ((g_et_next_event_tick) && (et_get_count_tick() < g_et_next_event_tick)) {
        return;
    }

    while (1) {
        et_node_t* phead = get_ready_event_node();
        if (phead == NULL) break;
        phead->func();
        et_event_next_ready_tick_update(phead);
    }
}

event_handler et_event_create(uint32_t period, timer_callback_t func) {
    // 参数合法性判断
    if ((period <= 0) || (NULL == func)) {
        return NULL;
    }

    // 新增计时事件
    if (NULL == g_et_link_list) {
        g_et_link_list = et_link_create_dynamically();
        if (NULL == g_et_link_list) return NULL;
    }

    // 新建易定时事件
    et_node_t* new_node = (et_node_t*)ET_MALLOC(sizeof(et_node_t));
    if (NULL == new_node) {
        return NULL;
    }

    new_node->func            = func;
    new_node->next            = NULL;
    new_node->pre             = NULL;
    new_node->period          = period;
    new_node->next_ready_tick = et_get_count_tick() + period;

    // 插入事件节点
    int ret = et_link_insert_dynamically(new_node);
    if (ret == false) {
        ET_FREE(new_node);
        return NULL;
    }

    return (event_handler)new_node;
}

bool et_event_del(event_handler event) {
    if (NULL == event) return false;

    // 判断列表中是否存在该event
    et_node_t* del_node = (et_node_t*)event;
    et_node_t* phead    = g_et_link_list;

    while (phead && phead != del_node) {
        phead = phead->next;
    }

    if (phead != del_node) return false;  // 未找到节点

    // 节点删除后要判断是否更新全局最早事件
    if (del_node->next_ready_tick == g_et_next_event_tick) {
        g_et_next_event_tick = (NULL == del_node->next) ? 0 : del_node->next->next_ready_tick;
    }

    // 节点移除
    et_event_node_remove(phead);
    ET_FREE(phead);
    return true;
}
