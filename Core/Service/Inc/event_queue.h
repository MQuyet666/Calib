/**
*   @file    event_queue.h
*   @version 1.0.0
*   @brief   Event queue implementation.
*   @details FIFO circular queue for event buffering.
*/

#ifndef EVENT_QUEUE_H
#define EVENT_QUEUE_H

#ifdef __cplusplus
extern "C"{
#endif

/*==================================================================================================
*                                        INCLUDE FILES
==================================================================================================*/
#include "app_events.h"

/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/
#define EVENT_QUEUE_SW_MAJOR_VERSION             1
#define EVENT_QUEUE_SW_MINOR_VERSION             0
#define EVENT_QUEUE_SW_PATCH_VERSION             0

/*==================================================================================================
*                                          CONSTANTS
==================================================================================================*/
#define EVENT_QUEUE_SIZE    16u    /**< @brief Maximum number of events in queue */

/*==================================================================================================
*                                      DEFINES AND MACROS
==================================================================================================*/

/*==================================================================================================
*                                             ENUMS
==================================================================================================*/

/*==================================================================================================
*                                STRUCTURES AND OTHER TYPEDEFS
==================================================================================================*/

/**
* @brief   Event queue structure.
* @details Circular FIFO queue for event buffering.
*/
typedef struct {
    Event_t events[EVENT_QUEUE_SIZE];    /**< @brief Event buffer */
    uint8_t head;                        /**< @brief Queue head index */
    uint8_t tail;                        /**< @brief Queue tail index */
    uint8_t count;                       /**< @brief Number of events in queue */
} EventQueue_t;

/*==================================================================================================
*                                GLOBAL VARIABLE DECLARATIONS
==================================================================================================*/

/*==================================================================================================
*                                    FUNCTION PROTOTYPES
==================================================================================================*/

/**
* @brief          Initialize event queue.
* @details        Resets all queue parameters to initial state.
*
* @param[in,out]  queue  Pointer to event queue structure.
*
* @return         None
*/
void EventQueue_Init(EventQueue_t *queue);

/**
* @brief          Push event to queue.
* @details        Adds event to the tail of the queue (FIFO).
*
* @param[in,out]  queue  Pointer to event queue structure.
* @param[in]      event  Pointer to event to be added.
*
* @return         Success status
* @retval true    Event added successfully
* @retval false   Queue is full, event not added
*/
bool EventQueue_Push(EventQueue_t *queue, const Event_t *event);

/**
* @brief          Pop event from queue.
* @details        Retrieves and removes event from head of queue (FIFO).
*
* @param[in,out]  queue  Pointer to event queue structure.
* @param[out]     event  Pointer to store retrieved event.
*
* @return         Success status
* @retval true    Event retrieved successfully
* @retval false   Queue is empty
*/
bool EventQueue_Pop(EventQueue_t *queue, Event_t *event);

/**
* @brief          Check if queue is empty.
* @details        Returns true if queue contains no events.
*
* @param[in]      queue  Pointer to event queue structure.
*
* @return         Empty status
* @retval true    Queue is empty
* @retval false   Queue contains events
*/
bool EventQueue_IsEmpty(const EventQueue_t *queue);

/**
* @brief          Get number of events in queue.
* @details        Returns current event count.
*
* @param[in]      queue  Pointer to event queue structure.
*
* @return         Number of events in queue
*/
uint8_t EventQueue_GetCount(const EventQueue_t *queue);

#ifdef __cplusplus
}
#endif

#endif /* EVENT_QUEUE_H */
