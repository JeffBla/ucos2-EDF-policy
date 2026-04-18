/*
 *
 *  * log_shared.c
 *
 *   *
 *
 *    *  Created on: 2026/4/2
 *
 *     *      Author: CPS
 *
 *      */

#include "log_shared.h"


volatile struct log_entry log_buf[LOG_SIZE] =  {{0}};
volatile INT16U log_write_idx = 0;
volatile INT16U log_read_idx = 0;
volatile INT8U stop_all_tasks = 0;
