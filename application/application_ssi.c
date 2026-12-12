/**
 * Copyright (c) 2024 NewmanIsTheStar
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */


#include "lwip/sockets.h"
#include "lwip/apps/httpd.h"
#include "calendar.h"
#include "utility.h"
#include "application_config.h"
#include "pluto.h"
#include "system_web.h"
#include "application_web.h"
// #include "hc_task.h"
#include "system_ssi.h"

#ifdef USE_GIT_HASH_AS_VERSION
#include "githash.h"
#endif

extern uint32_t unix_time;
extern APP_WEB_VARIABLES_T app_web;
extern SYS_WEB_VARIABLES_T sys_web;
extern APP_CONFIG_T config;




u16_t application_ssi_handler(int iIndex, char *pcInsert, int iInsertLen, void *connection_state, int *error_status)
{
    size_t printed;
    long temp;
    int i;
    
    *error_status = 0;

    switch(iIndex) 
    {
        // *** application  SSI start ***

        case SSI_wind: // wind
        {
            i = app_web.anemometer_wind_speed;

            if (!sys->use_archaic_units)
            {
                printed = snprintf(pcInsert, iInsertLen, "%d.%d", i/10, i%10); 
            }
            else
            {
                temp = (i*3281 + 500)/1000;
                printed = snprintf(pcInsert, iInsertLen, "%ld.%ld", temp/10, temp%10);
            }              
        } 
        break;    
        case SSI_anip: // anemometer ip address           
        {
            printed = snprintf(pcInsert, iInsertLen, "%s", cfg->anemometer_remote_ip); 
        }
        break;
        case SSI_anen: // anemometer enable
        {
            printed = snprintf(pcInsert, iInsertLen, "%s", cfg->anemometer_remote_enable?"checked":""); 
        }
        break;   
        case SSI_adcmin: // adc minimum value           
        {
            printed = snprintf(pcInsert, iInsertLen, "%d", app_web.anemometer_adc_min); 
        }
        break;
        case SSI_adcmax: // adc maximum value           
        {
            printed = snprintf(pcInsert, iInsertLen, "%d", app_web.anemometer_adc_max); 
        }
        break;     
        case SSI_angpio:
        {
            if (gpio_valid(cfg->anemometer_adc_gpio))
            {
                printed = snprintf(pcInsert, iInsertLen, "%d", cfg->anemometer_adc_gpio);
            }
            else
            {
                printed = snprintf(pcInsert, iInsertLen, "none");
            }
        }        
        break;                                 

         // *** application  SSI end ***
        /************************************************************************************************/

        default:
        {
            printed = snprintf(pcInsert, iInsertLen, "Unhandled SSI tag");   
            *error_status = 1; 
        }
        break;                 
    }


    return ((u16_t)printed);
}



