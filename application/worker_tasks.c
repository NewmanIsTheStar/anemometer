/**
 * Copyright (c) 2024 NewmanIsTheStar
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "FreeRTOS.h"
#include "task.h"
#include "worker_tasks.h"

#include "message.h"
#include "anemometer.h"
//#include "shell.h"

// worker tasks to launch and monitor
WORKER_TASK_T worker_tasks[] =
{
  //  function            name                stack   priority            
  {   anemometer_task,"Anemometer Task",      8096,   1},       
  {   message_task,   "Message Task",         1024,   1},       

  // {   shell_task,       "Shell Task",        8096,   1},   

    // end of table
    {   NULL,           NULL,               0,      0,         }
};


