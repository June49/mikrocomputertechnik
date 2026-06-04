#ifndef _NONOS_H_
#define _NONOS_H_

#define SEMAPHORE_WAIT_FOREVER ~(0UL)
#define SEMAPHORE_NO_WAIT       (0)

typedef  void *MutexP_Handle;

typedef enum {
    SEMAPHORE_MODE_COUNTING = 0,
    SEMAPHORE_MODE_BINARY
} SEMAPHORE_MODE_TypeDef;

typedef enum {
    SEMAPHORE_OK = 0,
    SEMAPHORE_TIMEOUT = -1
} SEMAPHORE_STATUS_TypeDef;

typedef struct {
    SEMAPHORE_MODE_TypeDef mode;
    void (*callback)(void);
    uint32_t maxCount;
    volatile uint32_t count;
} SEMAPHORE_OBJ_TypeDef;

//#define NONOS_USE_HEAP

#ifdef NONOS_USE_HEAP
typedef void *SemaphoreP_Handle;
#else
typedef SEMAPHORE_OBJ_TypeDef *SemaphoreP_Handle;
#endif

SemaphoreP_Handle SemaphoreP_create( SemaphoreP_Handle handle, unsigned int count, SEMAPHORE_MODE_TypeDef mode, void (*callback)(void) );
void SemaphoreP_delete(SemaphoreP_Handle handle);
void SemaphoreP_post(SemaphoreP_Handle handle);
SEMAPHORE_STATUS_TypeDef SemaphoreP_pend(SemaphoreP_Handle handle, uint32_t timeout);

#endif
