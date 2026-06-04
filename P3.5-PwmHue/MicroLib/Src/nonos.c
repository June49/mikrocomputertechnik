#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include "driverlib/inc/hw_types.h"
#include "driverlib/interrupt.h"
#include "microlib/inc/system.h"
#include "microlib/inc/nonos.h"

/*
typedef struct _MutexP_Config {
    uint32_t dummy;
} MutexP_Config;

MutexP_Handle MutexP_create(MutexP_Params *params)
{
    MutexP_Config *pMutex;
    //dynamically allocating memory for the mutex struct
    pMutex = (MutexP_Config *)malloc(sizeof(MutexP_Config));
    return ((MutexP_Handle)pMutex);
}

void MutexP_delete(MutexP_Handle handle)
{
    if (handle != NULL) {
        //MutexP_destruct((MutexP_Struct *)handle);
        free(handle);
    }
}

uintptr_t MutexP_lock(MutexP_Handle handle)
{
    return (0);
}

void MutexP_unlock(MutexP_Handle handle, uintptr_t key)
{
    return;
}
 */

#define MAXCOUNT 0xffff

#include "MicroLib/Inc/uart.h"

SemaphoreP_Handle SemaphoreP_create( SemaphoreP_Handle handle, unsigned int count, SEMAPHORE_MODE_TypeDef mode, void (*callback)(void) ) {
#ifdef NONOS_USE_HEAP
    handle = (SemaphoreP_Handle)malloc(sizeof(SEMAPHORE_OBJ_TypeDef));
    if( handle == NULL ) {
        return NULL;
    }
#endif
    SEMAPHORE_OBJ_TypeDef *pSemaphore = (SEMAPHORE_OBJ_TypeDef *)handle;
    pSemaphore->mode = mode;
    pSemaphore->callback = callback;
    if (mode == SEMAPHORE_MODE_COUNTING) {
        pSemaphore->count = count;
        pSemaphore->maxCount = MAXCOUNT;
    } else {
        pSemaphore->maxCount = 1;
        if (count != 0) {
            pSemaphore->count = 1;
        }
        else {
            pSemaphore->count = 0;
        }
    }
    return (handle);
}

void SemaphoreP_delete(SemaphoreP_Handle handle) {
#ifdef NONOS_USE_HEAP
    free(handle);
#endif
}

void SemaphoreP_post(SemaphoreP_Handle handle) {
    SEMAPHORE_OBJ_TypeDef *pSemaphore = (SEMAPHORE_OBJ_TypeDef *)handle;
    bool IntDisabled;
    IntDisabled = IntMasterDisable();
    if (pSemaphore->count < pSemaphore->maxCount) {
        (pSemaphore->count)++;
    }
    if( !IntDisabled ) {
        IntMasterEnable();
    }
}

SEMAPHORE_STATUS_TypeDef SemaphoreP_pend(SemaphoreP_Handle handle, uint32_t timeout) {
    SEMAPHORE_OBJ_TypeDef  *pSemaphore = (SEMAPHORE_OBJ_TypeDef *)handle;
    SEMAPHORE_STATUS_TypeDef status;
    uint32_t TimeStart;
    bool IntDisabled;
    IntDisabled = IntMasterDisable();
    TimeStart = GetTick();
    while ((pSemaphore->count == 0) &&
            ((timeout == SEMAPHORE_WAIT_FOREVER) || GetTick()-TimeStart<timeout)) {

        if( !IntDisabled ) {
            IntMasterEnable();
        }
        if (pSemaphore->callback != NULL) {
            pSemaphore->callback();
        }
        IntDisabled = IntMasterDisable();
    }

    if (pSemaphore->count > 0) {
        (pSemaphore->count)--;
        status = SEMAPHORE_OK;
    } else {
        status = SEMAPHORE_TIMEOUT;
    }

    if( !IntDisabled ) {
        IntMasterEnable();
    }
    return (status);
}

