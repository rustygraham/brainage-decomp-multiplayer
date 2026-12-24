/* HLE NitroSDK OS, DC, and PM subsystem for single-threaded wasm32 execution. */

#include "hle_internal.h"
#include "hle_mic.h"
#include "nds_mmio.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* 8 MiB virtual Nintendo DS Main RAM Arena for AppHeap_Init() */
#define MAIN_ARENA_SIZE (8u * 1024u * 1024u)
__attribute__((aligned(32))) static uint8_t g_main_arena[MAIN_ARENA_SIZE];

static void (*g_irq_vblank_fn)(void) = 0;
static void (*g_irq_hblank_fn)(void) = 0;
static uint32_t g_irq_mask = 0;
static uint32_t g_ime_enabled = 0;
static uint64_t g_os_ticks = 0;
static int g_os_terminated = 0;
static int g_lcd_power = 1;
static int g_amp_enabled = 0;
static int g_amp_gain = 0;
static int g_next_lock_id = 0x40;

/* Known cooperative worker symbols from game/ & middleware/ */
extern void JobWorker_ThreadMain(void);
extern void Hwr_WorkerThreadMain(void *arg);
extern void Hwr_ProcessJob(void *msg);
extern void Asri_RecognitionThread(void *arg);
extern void Image_ScaleTiled4bpp(void *src, int32_t sw, int32_t sh, void *dst, int32_t dw, int32_t dh);

typedef struct {
    uint32_t fn;
    void    *arg;
    int      terminated;
    int      is_msg_worker;
} FakeThread;

#define MAX_THREADS 16
static struct {
    void      *key;
    FakeThread th;
} g_threads[MAX_THREADS];
static int g_thread_count = 0;

typedef struct {
    void     *key;
    uint32_t *buf;
    int32_t   cap;
    int32_t   head;
    int32_t   count;
} FakeQueue;

#define MAX_QUEUES 16
static FakeQueue g_queues[MAX_QUEUES];
static int g_queue_count = 0;

extern void *g_JobWorker;
extern void *g_HwrMsgQueue;

typedef struct {
    uint32_t done;
    uint32_t arguments[6];
} WorkerJobMirror;

static FakeThread *find_or_add_thread(void *key) {
    int i;
    for (i = 0; i < g_thread_count; i++) {
        if (g_threads[i].key == key) {
            return &g_threads[i].th;
        }
    }
    if (g_thread_count < MAX_THREADS) {
        g_threads[g_thread_count].key = key;
        memset(&g_threads[g_thread_count].th, 0, sizeof(FakeThread));
        return &g_threads[g_thread_count++].th;
    }
    return 0;
}

static FakeQueue *find_or_add_queue(void *key) {
    int i;
    for (i = 0; i < g_queue_count; i++) {
        if (g_queues[i].key == key) {
            return &g_queues[i];
        }
    }
    if (g_queue_count < MAX_QUEUES) {
        g_queues[g_queue_count].key = key;
        memset(&g_queues[g_queue_count], 0, sizeof(FakeQueue));
        g_queues[g_queue_count].key = key;
        return &g_queues[g_queue_count++];
    }
    return 0;
}

void hle_os_reset(void) {
    g_irq_vblank_fn = 0;
    g_irq_hblank_fn = 0;
    g_irq_mask = 0;
    g_ime_enabled = 0;
    g_os_ticks = 0;
    g_os_terminated = 0;
    g_lcd_power = 1;
    g_amp_enabled = 0;
    g_amp_gain = 0;
    g_next_lock_id = 0x40;
    g_thread_count = 0;
    g_queue_count = 0;
}

void hle_os_on_frame_start(void) {
    /* ~5593 ticks per 60Hz frame (33.514 MHz / 64 / 60) */
    g_os_ticks += 5593ULL;
}

void hle_os_fire_vblank(void) {
    /* Increment HW_VBLANK_COUNT_BUF (0x027FFC3C) and set VBlank flag in DTCM */
    NDS_REG32(0x027FFC3CU) = NDS_REG32(0x027FFC3CU) + 1u;
    NDS_REG32(0x027E3FF8U) |= 1u;
    if (g_irq_vblank_fn && (g_irq_mask & 1u)) {
        g_irq_vblank_fn();
    }
}

void hle_os_fire_hblank(void) {
    if (g_irq_hblank_fn && (g_irq_mask & 2u)) {
        g_irq_hblank_fn();
    }
}

int hle_os_was_terminated(void) {
    return g_os_terminated;
}

/* ---- Cache ops (no-op on wasm32) ---- */

void DC_FlushAll(void) {
}

void DC_FlushRange(const void *addr, uint32_t size) {
    (void)addr;
    (void)size;
}

void DC_InvalidateRange(void *addr, uint32_t size) {
    (void)addr;
    (void)size;
}

/* ---- OS init / interrupts / IRQs ---- */

void OS_Init(void) {
}

void OS_InitTick(void) {
}

void OS_InitAlarm(void) {
}

void OS_InitThread(void) {
}

int OS_IsTickAvailable(void) {
    return 1;
}

int OS_IsAlarmAvailable(void) {
    return 1;
}

int OS_IsThreadAvailable(void) {
    return 1;
}

uint32_t OS_DisableInterrupts(void) {
    uint32_t prev = g_ime_enabled;
    g_ime_enabled = 0;
    return prev;
}

void OS_EnableInterrupts(void) {
    g_ime_enabled = 1;
}

void OS_RestoreInterrupts(uint32_t state) {
    g_ime_enabled = state;
}

void OS_SetIrqFunction(uint32_t mask, void (*fn)(void)) {
    if (mask & 1u) {
        g_irq_vblank_fn = fn;
    }
    if (mask & 2u) {
        g_irq_hblank_fn = fn;
    }
}

uint32_t OS_EnableIrqMask(uint32_t mask) {
    uint32_t prev = g_irq_mask;
    g_irq_mask |= mask;
    NDS_REG32(0x04000210U) = g_irq_mask;
    return prev;
}

uint32_t OS_DisableIrqMask(uint32_t mask) {
    uint32_t prev = g_irq_mask;
    g_irq_mask &= ~mask;
    NDS_REG32(0x04000210U) = g_irq_mask;
    return prev;
}

void OS_WaitIrq(int32_t clear, int32_t mask) {
    (void)clear;
    /* In single-frame browser stepping, VBlank is fired cleanly right here
     * at the end of App_UpdateFrame() so HBlank/VBlank state stays synchronized. */
    if (mask & 1) {
        hle_os_fire_vblank();
    }
}

void OS_Sleep(int32_t msec) {
    (void)msec;
}

void OS_Terminate(void) {
    g_os_terminated = 1;
}

void OS_ResetSystem(int32_t param) {
    (void)param;
}

void OSi_ReferSymbol(const void *sym) {
    (void)sym;
}

/* ---- Arena & Lock IDs ---- */

void *OS_GetArenaLo(int32_t id) {
    (void)id;
    return (void *)&g_main_arena[0];
}

void *OS_GetArenaHi(int32_t id) {
    (void)id;
    return (void *)&g_main_arena[MAIN_ARENA_SIZE];
}

int OS_GetLockID(void) {
    return g_next_lock_id++;
}

/* ---- Owner Info & MAC ---- */

void OS_GetMacAddress(uint16_t *mac) {
    if (mac) {
        mac[0] = 0x0900;
        mac[1] = 0x56BF;
        mac[2] = 0x1234;
    }
}

extern void WebNet_FillOwnerInfo(void *info_ptr);

void OS_GetOwnerInfo(void *info_ptr) {
    WebNet_FillOwnerInfo(info_ptr);
}

/* ---- Cooperative Threads, Mutexes, Message Queues ---- */

void OS_InitMutex(void *mutex) {
    if (mutex) {
        memset(mutex, 0, 16);
    }
}

void OS_LockMutex(void *mutex) {
    (void)mutex;
}

void OS_UnlockMutex(void *mutex) {
    (void)mutex;
}

void OS_CreateThread(void *th, void (*fn)(void *), void *arg, void *stackTop, uint32_t stackSize, uint32_t prio) {
    FakeThread *ft = find_or_add_thread(th);
    (void)stackTop;
    (void)stackSize;
    (void)prio;
    if (!ft) {
        return;
    }
    ft->fn = (uint32_t)(uintptr_t)fn;
    ft->arg = arg;
    ft->terminated = 0;
    ft->is_msg_worker = (
        (uintptr_t)fn == (uintptr_t)JobWorker_ThreadMain ||
        (uintptr_t)fn == (uintptr_t)Hwr_WorkerThreadMain
    ) ? 1 : 0;
}

void OS_WakeupThreadDirect(void *th) {
    FakeThread *ft = find_or_add_thread(th);
    if (!ft || ft->terminated) {
        return;
    }
    if (ft->is_msg_worker) {
        /* Message-queue workers execute each job synchronously in OS_SendMessage. */
        return;
    }
    if (ft->fn == (uint32_t)(uintptr_t)Asri_RecognitionThread) {
        /* Non-blocking incremental ASR: initialize now and step per frame in web_step_frame(). */
        hle_mic_asr_start(ft->arg);
        ft->terminated = 1;
        return;
    }
    if (ft->fn) {
        void (*entry)(void *) = (void (*)(void *))(uintptr_t)ft->fn;
        entry(ft->arg);
    }
    ft->terminated = 1;
}

void OS_ExitThread(void) {
}

int OS_IsThreadTerminated(void *th) {
    FakeThread *ft = find_or_add_thread(th);
    return (!ft || ft->terminated) ? 1 : 0;
}

void OS_JoinThread(void *th) {
    FakeThread *ft = find_or_add_thread(th);
    if (ft) {
        ft->terminated = 1;
    }
}

void OS_InitMessageQueue(void *q, void *buf, int32_t cap) {
    FakeQueue *fq = find_or_add_queue(q);
    if (!fq) {
        return;
    }
    fq->buf = (uint32_t *)buf;
    fq->cap = cap;
    fq->head = 0;
    fq->count = 0;
}

int32_t OS_SendMessage(void *q, void *msg, int32_t flags) {
    FakeQueue *fq = find_or_add_queue(q);
    (void)flags;

    /* Synchronous dispatch for JobWorker_ThreadMain queue */
    if (g_JobWorker && q == g_JobWorker && msg != 0) {
        WorkerJobMirror *job = (WorkerJobMirror *)msg;
        Image_ScaleTiled4bpp(
            (void *)(uintptr_t)job->arguments[0],
            (int32_t)job->arguments[1],
            (int32_t)job->arguments[2],
            (void *)(uintptr_t)job->arguments[3],
            (int32_t)job->arguments[4],
            (int32_t)job->arguments[5]
        );
        job->done = 1;
        return 1;
    }

    /* Synchronous dispatch for Hwr_WorkerThreadMain queue (Decuma HWR) */
    if (g_HwrMsgQueue && q == g_HwrMsgQueue && msg != 0) {
        Hwr_ProcessJob(msg);
        return 1;
    }

    if (!fq || !fq->buf || fq->cap <= 0 || fq->count >= fq->cap) {
        return 0;
    }
    fq->buf[(fq->head + fq->count) % fq->cap] = (uint32_t)(uintptr_t)msg;
    fq->count++;
    return 1;
}

int32_t OS_JamMessage(void *q, void *msg, int32_t flags) {
    FakeQueue *fq = find_or_add_queue(q);
    (void)flags;
    if (!fq || !fq->buf || fq->cap <= 0 || fq->count >= fq->cap) {
        return 0;
    }
    fq->head = (fq->head - 1 + fq->cap) % fq->cap;
    fq->buf[fq->head] = (uint32_t)(uintptr_t)msg;
    fq->count++;
    return 1;
}

int32_t OS_ReceiveMessage(void *q, void **msg, int32_t flags) {
    FakeQueue *fq = find_or_add_queue(q);
    (void)flags;
    if (!fq || !fq->buf || fq->count <= 0) {
        if (msg) {
            *msg = 0;
        }
        return 0;
    }
    if (msg) {
        *msg = (void *)(uintptr_t)fq->buf[fq->head];
    }
    fq->head = (fq->head + 1) % fq->cap;
    fq->count--;
    return 1;
}

/* Note: Brain Age decomp declares OS_SPrintf(buf, fmt, &a, &b) for scanning two ints */
void OS_SPrintf(const char *buf, const char *fmt, int *a, int *b) {
    if (buf && fmt) {
        sscanf(buf, fmt, a, b);
    }
}

/* ---- PM (Power Management) ---- */

void PM_Init(void) {
}

int32_t PM_GetLCDPower(void) {
    return g_lcd_power;
}

int32_t PM_SetLCDPower(int32_t mode) {
    g_lcd_power = mode ? 1 : 0;
    return 1; /* PM_RESULT_SUCCESS / non-zero OK */
}

void PM_GoSleepMode(int32_t trigger, int32_t logic, int32_t keyPattern) {
    (void)trigger;
    (void)logic;
    (void)keyPattern;
}

int PM_GetAmp(int *out) {
    if (out) *out = g_amp_enabled;
    return 0;
}

int PM_GetAmpGain(int *out) {
    if (out) *out = g_amp_gain;
    return 0;
}

int PM_SetAmp(int state) {
    g_amp_enabled = state;
    return 0;
}

int PM_SetAmpGain(int gain) {
    g_amp_gain = gain;
    return 0;
}
