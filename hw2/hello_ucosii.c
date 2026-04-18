/*
*********************************************************************************************************
*                                                uC/OS-II
*                                          The Real-Time Kernel
*
*                           (c) Copyright 1992-2002, Jean J. Labrosse, Weston, FL
*                                           All Rights Reserved
*
*                                               EXAMPLE #1
*********************************************************************************************************
*/

#include "includes.h"

#include <stdio.h>
#include <log_shared.h>
#include <string.h>


/*
*********************************************************************************************************
*                                               CONSTANTS
*********************************************************************************************************
*/

#define  TASK_STK_SIZE                 512       /* Size of each task's stacks (# of WORDs)            */
#define  N_TASKS                        3       /* Number of identical tasks                          */
#define TASKDISPPRIOR 					5
#define DISP_PERIOD						20

/*
*********************************************************************************************************
*                                               VARIABLES
*********************************************************************************************************
*/

OS_STK        TaskStk[N_TASKS][TASK_STK_SIZE];        /* Tasks stacks                                  */
OS_STK        TaskStartStk[TASK_STK_SIZE];
OS_STK        TaskDispStk[TASK_STK_SIZE];

int periods[N_TASKS] = {4, 5, 10};
int comp[N_TASKS] = {1, 2, 2};
int indices[N_TASKS];

/*
*********************************************************************************************************
*                                           FUNCTION PROTOTYPES
*********************************************************************************************************
*/

        void  Task(void *data);                       /* Function prototypes of tasks                  */
        void  TaskStart(void *data);                  /* Function prototypes of Startup task           */
static  void  TaskStartCreateTasks(void);
        void  TaskDisp(void *data);


/*$PAGE*/
/*
*********************************************************************************************************
*                                                MAIN
*********************************************************************************************************
*/

int g_base_release_time;
int isFirstTask = 1;

int  main (void)
{
    OSInit();                                              /* Initialize uC/OS-II                      */
    OSTaskCreate(TaskStart, (void *)0, &TaskStartStk[TASK_STK_SIZE - 1], 0);
    OSStart();                                             /* Start multitasking                       */
    return 0;
}


/*
*********************************************************************************************************
*                                              STARTUP TASK
*********************************************************************************************************
*/
void  TaskStart (void *pdata)
{
#if OS_CRITICAL_METHOD == 3
    OS_CPU_SR cpu_sr;
#endif

    OSTCBCur->period = 1;
    OSTCBCur->absDeadline  = 1;

    pdata = pdata;                                         /* Prevent compiler warning                 */

    OS_ENTER_CRITICAL();
    OSTimeSet(0);
    TaskStartCreateTasks();                                /* Create all the application tasks         */
    OS_EXIT_CRITICAL();

    OSTimeSet(0);
    OSTaskDel(OS_PRIO_SELF);                               /* Startup done: let worker tasks run       */
}

/*$PAGE*/
/*
*********************************************************************************************************
*                                             CREATE TASKS
*********************************************************************************************************
*/

int partition(int arr[], int low, int high) {
    int pivot;
    int i;
    int j;
    int temp;

    pivot = periods[arr[high]];
    i = low - 1;

    for (j = low; j < high; j++) {
        if (periods[arr[j]] < pivot) {
            i++;
            temp = arr[i];
            arr[i] = arr[j];
            arr[j] = temp;
        }
    }

    temp = arr[i + 1];
    arr[i + 1] = arr[high];
    arr[high] = temp;

    return i + 1;
}

void quick_index_sort(int arr[], int low, int high) {
    if (low < high) {
        int pi = partition(arr, low, high);
        quick_index_sort(arr, low, pi - 1);
        quick_index_sort(arr, pi + 1, high);
    }
}

static  void  TaskStartCreateTasks (void)
{
#if OS_CRITICAL_METHOD == 3
    OS_CPU_SR cpu_sr;
#endif

    INT8U  i;
    INT8U  err;
    OS_TCB *ptcb;

    for (i = 0; i < N_TASKS; i++) {
        indices[i] = i;
    }
    quick_index_sort(indices, 0, N_TASKS - 1);

    INT32U base_time;
    base_time = OSTimeGet();
    for (i = 0; i < N_TASKS; i++) {
    	INT8U prio = i + 1;
	   err = OSTaskCreate(Task, (void *)&comp[indices[i]], &TaskStk[indices[i]][TASK_STK_SIZE - 1], prio);
//	   if (err != OS_NO_ERR) {
//		   printf("\nCreate task prio %d failed err=%u", prio, (unsigned int)err);
//	   }

	   OS_ENTER_CRITICAL();
	   ptcb = OSTCBPrioTbl[prio];
	   if (ptcb != (OS_TCB *)0) {
		   ptcb->period       = periods[indices[i]];
		   ptcb->releaseTime  = base_time;
		   ptcb->absDeadline  = base_time + ptcb->period;
		   ptcb->compTime     = comp[indices[i]];
		   ptcb->missReported = 0;
	   }
	   OS_EXIT_CRITICAL();
   }
   err = OSTaskCreate(TaskDisp, (void *)0, &TaskDispStk[TASK_STK_SIZE - 1], TASKDISPPRIOR);
//   if (err != OS_NO_ERR) {
//	   printf("\nCreate TaskDisp failed err=%u", (unsigned int)err);
//   }

   OS_ENTER_CRITICAL();
   ptcb = OSTCBPrioTbl[TASKDISPPRIOR];
   if (ptcb != (OS_TCB *)0) {
	   ptcb->period       = DISP_PERIOD;
	   ptcb->releaseTime  = base_time;
	   ptcb->absDeadline  = base_time + ptcb->period;
	   ptcb->compTime     = 1;
	   ptcb->missReported = 0;
	   ptcb->isPrinter = 1;
   }
   OS_EXIT_CRITICAL();
}

/*
*********************************************************************************************************
*                                                  TASKS
*********************************************************************************************************
*/

void  Task (void *pdata)
{
#if OS_CRITICAL_METHOD == 3
    OS_CPU_SR cpu_sr;
#endif
    INT8U exec_time;
    INT32U now, delay;

    exec_time = *(int *)pdata;

    while (1) {
    	if (stop_all_tasks) {
    		OSTimeDly(100);
			continue;
		}
        while (1) {
        	if (stop_all_tasks) {
        		OSTimeDly(100);
				continue;
			}

            OS_ENTER_CRITICAL();
            if (OSTCBCur->compTime <= 0) {
                OS_EXIT_CRITICAL();
                break;
            }
            OS_EXIT_CRITICAL();
        }

        OS_ENTER_CRITICAL();
        OSTCBCur->releaseTime += OSTCBCur->period;    /* next job release time */
        OSTCBCur->absDeadline  = OSTCBCur->releaseTime + OSTCBCur->period;
		OSTCBCur->compTime     = exec_time;
		OSTCBCur->missReported = 0;

        now = OSTimeGet();
        delay = (OSTCBCur->releaseTime > now) ? (OSTCBCur->releaseTime - now) : 0;
        OS_EXIT_CRITICAL();
        if (delay > 0) {
            OSTimeDly(delay);
        }
    }
}

void  TaskDisp (void *data)
{
#if OS_CRITICAL_METHOD == 3                                /* Allocate storage for CPU status register */
    OS_CPU_SR  cpu_sr;
#endif

    INT32U now, delay;

    struct log_entry entry;
    INT8U      hasEntry;

    data = data;

    while(1) {
    	while(1){
			hasEntry = 0;
			OS_ENTER_CRITICAL();
			if (log_write_idx != log_read_idx) {
				entry = log_buf[log_read_idx];
				log_read_idx = (log_read_idx + 1) % LOG_SIZE;
				hasEntry = 1;
			}
			OS_EXIT_CRITICAL();

			if (hasEntry) {
				if(entry.type == LOG_EVENT_MISS){
					printf("\ntime: %d, task%d exceed deadline",
						 (unsigned long)entry.timestamp,
						 indices[entry.from - 1] + 1);
					OSTimeDly(5);
					return;
				} else {
					printf("\n%10lu %-10s %5u %5u",
							(unsigned long)entry.timestamp,
							entry.info,
							(unsigned int)entry.from,
							(unsigned int)entry.to);
				}
			}else{
				break;
			}
    	}

    	OS_ENTER_CRITICAL();
    	OSTCBCur->releaseTime += OSTCBCur->period;    /* next job release time */
		OSTCBCur->absDeadline  = OSTCBCur->releaseTime + OSTCBCur->period;
		OSTCBCur->missReported = 0;

        now = OSTimeGet();
        delay = (OSTCBCur->releaseTime > now) ? (OSTCBCur->releaseTime - now) : 0;
        OS_EXIT_CRITICAL();
        if (delay > 0) {
            OSTimeDly(delay);
        }
    }
}
