/*
 * log_shared.h
 *
 *  Created on: 2026/4/2
 *      Author: CPS
 */

#ifndef LOG_SHARED_H_
#define LOG_SHARED_H_

#include "ucos_ii.h"

#define LOG_EVENT_MISS 1
#define LOG_EVENT_SWITCH 2

#define LOG_SIZE 500

struct log_entry {
    INT32U timestamp;
    char info[32];
    int from;
    int type;
    int to;
};

extern volatile INT8U stop_all_tasks;
extern volatile struct log_entry log_buf[LOG_SIZE];
extern volatile INT16U log_write_idx;
extern volatile INT16U log_read_idx;

#endif /* LOG_SHARED_H_ */
