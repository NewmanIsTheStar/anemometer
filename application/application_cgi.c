/**
 * Copyright (c) 2024 NewmanIsTheStar
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

 #define _GNU_SOURCE
 
#include "lwip/apps/fs.h"
#include "lwip/sockets.h"
#include "FreeRTOS.h"
#include "task.h"
#include "utility.h"
#include "application_config.h"
#include "worker_tasks.h"
#include "pluto.h"
#include "system_web.h"
#include "application_web.h"
#include "shell.h"
#include "config.h"
#include "utility.h"
#include "system_cgi.h"



extern APP_CONFIG_T config;
extern APP_WEB_VARIABLES_T app_web;
extern SYS_WEB_VARIABLES_T sys_web;
extern WORKER_TASK_T worker_tasks[];

// extern char current_calendar_web_page[50];


// /*!
//  * \brief cgi handler
//  *
//  * \param[in]  iIndex       index of cgi handler in cgi_handlers table
//  * \param[in]  iNumParams   number of parameters
//  * \param[in]  pcParam      parameter name
//  * \param[in]  pcValue      parameter value 
//  * 
//  * \return nothing
//  */
// const char * cgi_anemometer_settings(int iIndex, int iNumParams, char *pcParam[], char *pcValue[], WEB_SESSION_STATE_T *connection_state)
// {
//     int i = 0;
//     char *param = NULL;
//     char *value = NULL;
       
//     //dump_parameters(iIndex, iNumParams, pcParam, pcValue);

//     // set off by default
//     // cfg->anemometer_remote_enable  = 0; 

//     i = 0;
//     while (i < iNumParams)
//     {
//         param = pcParam[i];
//         value = pcValue[i];

//         if (param && value)
//         {
//             //printf("Parameter: %s has Value: %s\n", param, value);

//             if (strcasecmp("anip", param) == 0)
//             {
//                 STRNCPY(cfg->anemometer_remote_ip, value, sizeof(cfg->anemometer_remote_ip));
//             }
            
//             if (strcasecmp("anen", param) == 0)
//             {
//                 if (value[0])
//                 {
//                     cfg->anemometer_remote_enable = 1;
//                 } 
//                 else
//                 {
//                     cfg->anemometer_remote_enable = 0;  // this should never happen, since the parameter is only passed if "on"
//                 }   
//             } 
//         }

//         i++;
//     }

//     // Send the next page back to the user
//     config_changed();
//     return "/weather.shtml";   //TODO: WTF?!!!
// }

/*!
 * \brief cgi handler
 *
 * \param[in]  iIndex       index of cgi handler in cgi_handlers table
 * \param[in]  iNumParams   number of parameters
 * \param[in]  pcParam      parameter name
 * \param[in]  pcValue      parameter value 
 * 
 * \return nothing
 */
const char * cgi_anemometer_gpio_handler(int iIndex, int iNumParams, char *pcParam[], char *pcValue[], WEB_SESSION_STATE_T *connection_state)
{
    int i = 0;
    char *param = NULL;
    char *value = NULL;
    int len = 0;
    int temp = 0;
       

    dump_parameters(iIndex, iNumParams, pcParam, pcValue);

    i = 0;
    while (i < iNumParams)
    {
        param = pcParam[i];
        value = pcValue[i];

        if (param && value)
        {
            printf("Parameter: %s has Value: %s\n", param, value);    

            len = strlen(param);

            if (strcasecmp("angpio", param) == 0)
            {
                if (!strcasestr(value, "none"))
                { 
                    sscanf(value, "%d", &temp);

                    //if (gpio_valid(temp))  // TODO: add generic ADC handling to gpio_valid
                    if ((temp == 26) ||  //ADC0
                        (temp == 27) ||  //ADC1
                        (temp == 28))    //ADC2
                    {
                        cfg->anemometer_adc_gpio = temp;
                    }
                }                
            }                                           
        }
        i++;
    }

    // write config changes to flash
    config_changed();
 
    // Send the next page back to the user
    return "/a_gpio.shtml";    
}


static const MY_CGI_T application_cgi_handlers[] = 
{
    // {"/cgi_anemometer.shtml",           cgi_anemometer_settings},     
    {"/cgi_a_gpio.shtml",               cgi_anemometer_gpio_handler},  
        
};

/**
 * Global CGI handler used when LWIP_HTTPD_CGI_SSI == 1 (new style)
 * 
 * @param uri The URI requested by the client (e.g., "/cgi_leds.shtml")
 * @param iNumParams Number of parameters parsed from the query string
 * @param pcParam Array of parameter name strings
 * @param pcValue Array of parameter value strings
 * @return The filename/URI of the page to load next (e.g., "/index.shtml")
 */
void application_cgi_handler(struct fs_file *file, const char* uri, int iNumParams, 
                       char **pcParam, char **pcValue, void *connection_state) 
{
    int i;
    WEB_SESSION_STATE_T *session = NULL;

    // all html files requiring cgi have file names begining with "/cgi_"
    if (strncasecmp("/cgi_", uri, 5) == 0)
    {        
        for(i=0; i<NUM_ROWS(application_cgi_handlers); i++)
        {
            //printf("checking CGI URI: %s vs %s\n", application_cgi_handlers[i].pcCGIName, uri);
            if (strcasecmp(application_cgi_handlers[i].pcCGIName, uri) == 0) 
            {
                if (application_cgi_handlers[i].pfnCGIHandler)
                {                
                    printf("calling handler for %s\n", application_cgi_handlers[i].pcCGIName);
                    application_cgi_handlers[i].pfnCGIHandler(0, iNumParams, pcParam, pcValue, (WEB_SESSION_STATE_T *)connection_state);
                }
                break;
            }
        }
    }
}


/**
 * Called by lwIP when an HTTP file is opened.
 * Return a pointer to your state data or NULL if not needed.
 */
void *fs_state_init(struct fs_file *file, const char *name)
{
    WEB_SESSION_STATE_T *session = NULL;

    if (strncasecmp("/cgi_", name, 5) == 0)
    {
        if (file->state == NULL)
        {
            // allocate block memory for this specific file request session
            session = (WEB_SESSION_STATE_T *)mem_malloc(sizeof(WEB_SESSION_STATE_T));
            if (session) 
            {
                // set baseline defaults
                session->hello_world_state_variable = 0; 

                // bind custom tracking struct directly to the file instance
                file->state = session;             
                //printf("allocated memory for web context @%p\n", session);
            }
        }
        else
        {
            printf("refusing to allocate memory for web context as it already exists\n");
        } 
    }

    return session; 
}

/**
 * Called by lwIP when an HTTP file is closed.
 * Use this to free memory allocated in fs_state_init.
 */
void fs_state_free(struct fs_file *file, void *state)
{
    if (state != NULL) 
    {
        //printf("RELEASING web context memory @%p\n", file->state);    
        mem_free(state);
        file->state = NULL;
    }    
}