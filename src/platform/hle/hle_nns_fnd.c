/* HLE NitroSystem NNS_Fnd (ExpHeap, FrmHeap allocator, and NARC archive mounting). */

#include "hle_internal.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* ---- Dynamic ExpHeap backed by malloc with exact alignment & free-size accounting ---- */

typedef struct ExpHeapState {
    uint32_t magic;
    uint32_t total_size;
    uint32_t used_size;
} ExpHeapState;

typedef struct AllocHeader {
    void    *raw_ptr;
    uint32_t req_size;
    uint32_t magic;
} AllocHeader;

#define EXP_HEAP_MAGIC 0x45585048u /* 'EXPH' */
#define ALLOC_MAGIC    0x414C4C43u /* 'ALLC' */

static ExpHeapState g_default_heap = { EXP_HEAP_MAGIC, 8u * 1024u * 1024u, 0u };

void hle_fnd_reset(void) {
    g_default_heap.magic = EXP_HEAP_MAGIC;
    g_default_heap.total_size = 8u * 1024u * 1024u;
    g_default_heap.used_size = 0u;
}

void *NNS_FndCreateExpHeapEx(void *memory, uint32_t size, uint16_t flags) {
    ExpHeapState *h;
    (void)flags;
    if (memory && size >= sizeof(ExpHeapState)) {
        h = (ExpHeapState *)memory;
        h->magic = EXP_HEAP_MAGIC;
        h->total_size = size;
        h->used_size = sizeof(ExpHeapState);
        return (void *)h;
    }
    hle_fnd_reset();
    return (void *)&g_default_heap;
}

void *NNS_FndAllocFromExpHeapEx(void *heap, uint32_t sz, int32_t align) {
    ExpHeapState *h = (ExpHeapState *)heap;
    uint32_t a = (align < 0) ? (uint32_t)(-align) : (uint32_t)align;
    size_t raw_sz;
    void *raw;
    uintptr_t aligned;
    AllocHeader *hdr;

    if (a < 4u) {
        a = 4u;
    }
    /* Round alignment up to power of two if needed */
    if ((a & (a - 1u)) != 0u) {
        uint32_t p = 4u;
        while (p < a && p < 4096u) {
            p <<= 1;
        }
        a = p;
    }
    if (sz == 0u) {
        sz = 4u;
    }

    raw_sz = (size_t)sz + (size_t)a + sizeof(AllocHeader);
    raw = calloc(1, raw_sz);
    if (!raw) {
        return 0;
    }
    aligned = ((uintptr_t)raw + sizeof(AllocHeader) + (a - 1u)) & ~(uintptr_t)(a - 1u);
    hdr = (AllocHeader *)(aligned - sizeof(AllocHeader));
    hdr->raw_ptr = raw;
    hdr->req_size = sz;
    hdr->magic = ALLOC_MAGIC;

    if (h && h->magic == EXP_HEAP_MAGIC) {
        h->used_size += sz;
    }
    return (void *)aligned;
}

void NNS_FndFreeToExpHeap(void *heap, void *mem) {
    ExpHeapState *h = (ExpHeapState *)heap;
    AllocHeader *hdr;
    if (!mem) {
        return;
    }
    hdr = (AllocHeader *)((uintptr_t)mem - sizeof(AllocHeader));
    if (hdr->magic != ALLOC_MAGIC) {
        return;
    }
    if (h && h->magic == EXP_HEAP_MAGIC) {
        if (h->used_size >= hdr->req_size) {
            h->used_size -= hdr->req_size;
        } else {
            h->used_size = 0;
        }
    }
    hdr->magic = 0;
    free(hdr->raw_ptr);
}

uint32_t NNS_FndGetTotalFreeSizeForExpHeap(void *heap) {
    ExpHeapState *h = (ExpHeapState *)heap;
    if (!h || h->magic != EXP_HEAP_MAGIC) {
        return 4u * 1024u * 1024u;
    }
    if (h->used_size >= h->total_size) {
        return 0u;
    }
    return h->total_size - h->used_size;
}

/* ---- NNSFndAllocator interface ---- */

typedef struct NNSFndAllocatorFunc {
    void *(*pfAlloc)(void *alloc, uint32_t size);
    void  (*pfFree)(void *alloc, void *mem);
} NNSFndAllocatorFunc;

typedef struct NNSFndAllocator {
    const NNSFndAllocatorFunc *pFunc;
    void    *pHeap;
    uint32_t heapParam1;
    uint32_t heapParam2;
} NNSFndAllocator;

void *NNSi_FndAllocForExpHeap(void *alloc, uint32_t size) {
    NNSFndAllocator *a = (NNSFndAllocator *)alloc;
    if (!a) {
        return NNS_FndAllocFromExpHeapEx(&g_default_heap, size, 4);
    }
    return NNS_FndAllocFromExpHeapEx(a->pHeap, size, (int32_t)a->heapParam1);
}

void NNSi_FndFreeForExpHeap(void *alloc, void *memory) {
    NNSFndAllocator *a = (NNSFndAllocator *)alloc;
    NNS_FndFreeToExpHeap(a ? a->pHeap : (void *)&g_default_heap, memory);
}

static const NNSFndAllocatorFunc g_alloc_vtable = {
    NNSi_FndAllocForExpHeap,
    NNSi_FndFreeForExpHeap,
};

void NNS_FndInitAllocatorForFrmHeap(void *alloc, void *heap, int32_t alignment) {
    NNSFndAllocator *a = (NNSFndAllocator *)alloc;
    if (!a) {
        return;
    }
    a->pFunc = &g_alloc_vtable;
    a->pHeap = heap;
    a->heapParam1 = (uint32_t)(alignment ? alignment : 4);
    a->heapParam2 = 0;
}

/* ---- NARC archive mounting forwarded to hle_fs.c ---- */
extern void hle_fs_mount_narc(void *ctx, const char *name, const void *narc_data);
extern void hle_fs_unmount_narc(void *ctx);

void NNS_FndMountArchive(void *ctx, const char *name, void *arc) {
    hle_fs_mount_narc(ctx, name, arc);
}

void NNS_FndUnmountArchive(void *ctx) {
    hle_fs_unmount_narc(ctx);
}
