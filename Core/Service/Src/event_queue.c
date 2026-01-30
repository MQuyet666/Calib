/**
*   @file    event_queue.c
*   @version 1.0.0
*   @brief   Event queue implementation.
*   @details FIFO circular queue operations.
*/

#ifdef __cplusplus
extern "C"{
#endif

/*==================================================================================================
*                                      INCLUDE FILES
==================================================================================================*/
#include "event_queue.h"
#include <string.h>

/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/
#define EVENT_QUEUE_SW_MAJOR_VERSION_C               1
#define EVENT_QUEUE_SW_MINOR_VERSION_C               0
#define EVENT_QUEUE_SW_PATCH_VERSION_C               0

/*==================================================================================================
*                                     FILE VERSION CHECKS
==================================================================================================*/
#if ((EVENT_QUEUE_SW_MAJOR_VERSION_C != EVENT_QUEUE_SW_MAJOR_VERSION) || \
     (EVENT_QUEUE_SW_MINOR_VERSION_C != EVENT_QUEUE_SW_MINOR_VERSION) || \
     (EVENT_QUEUE_SW_PATCH_VERSION_C != EVENT_QUEUE_SW_PATCH_VERSION))
    #error "Software Version Numbers of event_queue.c and event_queue.h are different"
#endif

/*==================================================================================================
*                          LOCAL TYPEDEFS (STRUCTURES, UNIONS, ENUMS)
==================================================================================================*/

/*==================================================================================================
*                                       LOCAL MACROS
==================================================================================================*/

/*==================================================================================================
*                                      LOCAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                      LOCAL VARIABLES
==================================================================================================*/

/*==================================================================================================
*                                      GLOBAL CONSTANTS
==================================================================================================*/

/*==================================================================================================
*                                      GLOBAL VARIABLES
==================================================================================================*/

/*==================================================================================================
*                                   LOCAL FUNCTION PROTOTYPES
==================================================================================================*/

/*==================================================================================================
*                                       LOCAL FUNCTIONS
==================================================================================================*/

/*==================================================================================================
*                                       GLOBAL FUNCTIONS
==================================================================================================*/

/**
* @brief   Initialize event queue.
*/
void EventQueue_Init(EventQueue_t *queue)
{
    if (queue != NULL) {
        queue->head = 0;
        queue->tail = 0;
        queue->count = 0;
        memset(queue->events, 0, sizeof(queue->events));
    }
}

/**
* @brief   Push event to queue.
*/
bool EventQueue_Push(EventQueue_t *queue, const Event_t *event)
{
    if (queue == NULL || event == NULL) {
        return false;
    }
    
    if (queue->count >= EVENT_QUEUE_SIZE) {
        return false;  /* Queue full */
    }
    
    /* Copy event to queue */
    queue->events[queue->tail] = *event;
    
    /* Update tail and count */
    queue->tail = (queue->tail + 1) % EVENT_QUEUE_SIZE;
    queue->count++;
    
    return true;
}

/**
* @brief   Pop event from queue.
*/
bool EventQueue_Pop(EventQueue_t *queue, Event_t *event)
{
    if (queue == NULL || event == NULL) {
        return false;
    }
    
    if (queue->count == 0) {
        return false;  /* Queue empty */
    }
    
    /* Copy event from queue */
    *event = queue->events[queue->head];
    
    /* Update head and count */
    queue->head = (queue->head + 1) % EVENT_QUEUE_SIZE;
    queue->count--;
    
    return true;
}

/**
* @brief   Check if queue is empty.
*/
bool EventQueue_IsEmpty(const EventQueue_t *queue)
{
    if (queue == NULL) {
        return true;
    }
    
    return (queue->count == 0);
}

/**
* @brief   Get number of events in queue.
*/
uint8_t EventQueue_GetCount(const EventQueue_t *queue)
{
    if (queue == NULL) {
        return 0;
    }
    
    return queue->count;
}

#ifdef __cplusplus
}
#endif
