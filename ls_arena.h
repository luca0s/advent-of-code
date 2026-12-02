#ifndef LS_ARENA_H
#define LS_ARENA_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define KILOBYTES(n) ((n) * (1ULL << 10))
#define MEGABYTES(n) ((n) * (1ULL << 20))
#define GIGABYTES(n) ((n) * (1ULL << 30))

#define ALIGN_UP_POW2(n, p)                                                    \
    (((uint64_t)(n) + ((uint64_t)(p) - 1)) & ~((uint64_t)(p) - 1))
#define ARENA_ALIGN _Alignof(max_align_t)

#define ARENA_PUSH_STRUCT(arena, type) arena_push(arena, sizeof(type), true)
#define ARENA_PUSH_STRUCT_NZ(arena, type) arena_push(arena, sizeof(type), false)
#define ARENA_POP_STRUCT(arena, type) arena_pop(arena, sizeof(type), true)
#define ARENA_POP_STRUCT_NZ(arena, type) arena_pop(arena, sizeof(type), false)

// *mem_arena pointers should be page aligned
// pos = 0 should be at location arena + sizeof(mem_arena)
// commited_size should be a multiple of the pagesize
// capacity should be a multiple of the pagesize
typedef struct {
    uint64_t pos;
    uint64_t commited_size;
    uint64_t capacity;
} mem_arena;

typedef struct {
    mem_arena *arena;
    uint64_t pos;
} mem_scratch_arena;

mem_arena *arena_create(uint64_t size);
void arena_destory(mem_arena *arena);

mem_scratch_arena arena_create_scratch(mem_arena *arena);
void arena_destory_scratch(mem_scratch_arena scratch);

void *arena_push(mem_arena *arena, uint64_t size, bool zero_memory);
void arena_pop_to(mem_arena *arena, uint64_t pos, bool zero_memory);
void arena_pop(mem_arena *arena, uint64_t size, bool zero_memory);
void arena_clear(mem_arena *arena, bool zero_memory);

#endif

#ifdef ARENA_IMPLEMENTATION
// #ifdef NULL

uint64_t plat_get_page_size();
void *plat_mem_reserve(uint64_t size);
void plat_mem_release(void *ptr, uint64_t size);
void plat_mem_commit(void *ptr, uint64_t size);
void plat_mem_decommit(void *ptr, uint64_t size);

mem_arena *arena_create(uint64_t size) {
    uint64_t pagesize = plat_get_page_size();
    uint64_t allocation_size = ALIGN_UP_POW2(size, pagesize);

    mem_arena *arena = (mem_arena *)plat_mem_reserve(allocation_size);
    plat_mem_commit(arena, pagesize);

    arena->pos = sizeof(mem_arena);
    arena->commited_size = pagesize;
    arena->capacity = allocation_size;

    return arena;
}

void arena_destory(mem_arena *arena) {
    plat_mem_release(arena, arena->capacity);
}

mem_scratch_arena arena_create_scratch(mem_arena *arena) {
    return (mem_scratch_arena){arena, arena->pos};
}
void arena_destory_scratch(mem_scratch_arena scratch) {
    arena_pop_to(scratch.arena, scratch.pos, true);
}

void *arena_push(mem_arena *arena, uint64_t size, bool zero_memory) {
    uint64_t aligned_pos = ALIGN_UP_POW2(arena->pos, ARENA_ALIGN);

    if (aligned_pos > arena->capacity || size > arena->capacity - aligned_pos) {
        fprintf(stderr, "arena_push: arena ran out of memory for push\n");
        exit(1);
    }

    uint64_t new_aligned_size = aligned_pos + size;

    if (new_aligned_size > arena->commited_size) {
        uint64_t pagesize = plat_get_page_size();
        uint64_t ammount_to_commit =
            ALIGN_UP_POW2(new_aligned_size - arena->commited_size, pagesize);

        plat_mem_commit((uint8_t *)arena + arena->commited_size,
                        ammount_to_commit);
        arena->commited_size += ammount_to_commit;
    }

    if (zero_memory) {
        memset((uint8_t *)arena + aligned_pos, 0, size);
    }

    arena->pos = new_aligned_size;
    return (uint8_t *)arena + aligned_pos;
}

void arena_pop_to(mem_arena *arena, uint64_t pos, bool zero_memory) {
    if (pos < sizeof(mem_arena) || pos > arena->pos) {
        fprintf(stderr, "arena_pop_to: invalid position\n");
        exit(1);
    }

    if (zero_memory) {
        memset((uint8_t *)arena + pos, 0, arena->pos - pos);
    }

    arena->pos = pos;

    uint64_t pagesize = plat_get_page_size();
    uint64_t new_commited_size = ALIGN_UP_POW2(arena->pos, pagesize);
    if (new_commited_size < arena->commited_size) {
        plat_mem_decommit((uint8_t *)arena + new_commited_size,
                          arena->commited_size - new_commited_size);
        arena->commited_size = new_commited_size;
    }
}

void arena_pop(mem_arena *arena, uint64_t size, bool zero_memory) {
    if (size > arena->pos - sizeof(mem_arena)) {
        fprintf(stderr,
                "arena_pop: cannot pop more than the size of the arena");
        exit(1);
    }

    arena_pop_to(arena, arena->pos - size, zero_memory);
}

void arena_clear(mem_arena *arena, bool zero_memory) {
    if (zero_memory) {
        memset((uint8_t *)arena + sizeof(mem_arena), 0,
               arena->commited_size - sizeof(mem_arena));
    }

    arena->pos = sizeof(mem_arena);

    uint64_t pagesize = plat_get_page_size();
    if (arena->commited_size > pagesize) {
        plat_mem_decommit((uint8_t *)arena + pagesize,
                          arena->commited_size - pagesize);
        arena->commited_size = pagesize;
    }
}

#if defined(__APPLE__) || defined(__linux__)
#include <sys/mman.h>
#include <unistd.h>

uint64_t plat_get_page_size() {
    uint64_t size = sysconf(_SC_PAGESIZE);
    if (size == -1) {
        perror("plat_get_page_size");
        exit(1);
    }

    return size;
}

void *plat_mem_reserve(uint64_t size) {
    void *mem_ptr =
        mmap(NULL, size, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mem_ptr == MAP_FAILED) {
        perror("plat_mem_reserve");
        exit(1);
    }

    return mem_ptr;
}

void plat_mem_release(void *ptr, uint64_t size) {
    if (munmap(ptr, size) == -1) {
        perror("plat_mem_release");
        exit(1);
    }
}

void plat_mem_commit(void *ptr, uint64_t size) {
    if (mprotect(ptr, size, PROT_READ | PROT_WRITE) == -1) {
        perror("plat_mem_commit");
        exit(1);
    }
}

void plat_mem_decommit(void *ptr, uint64_t size) {
    if (mprotect(ptr, size, PROT_NONE) == -1) {
        perror("plat_mem_decommit");
        exit(1);
    }
    if (madvise(ptr, size, MADV_DONTNEED) == -1) {
        perror("plat_mem_decommit");
        exit(1);
    }
}
#endif

#if defined(_WIN32)
#include "Windows.h"
uint64_t plat_get_page_size() {
    SYSTEM_INFO sys_info;
    GetSystemInfo(&sys_info);
    uint64_t size = sys_info.dwPageSize;

    return size;
}

void *plat_mem_reserve(uint64_t size) {
    void *mem_ptr = VirtualAlloc(NULL, size, MEM_RESERVE, PAGE_READWRITE);
    if (mem_ptr == NULL) {
        perror("plat_mem_reserve");
        exit(1);
    }

    return mem_ptr;
}

void plat_mem_release(void *ptr, uint64_t size) {
    if (VirtualFree(ptr, 0, MEM_RELEASE) == 0) {
        perror("plat_mem_release");
        exit(1);
    }
}

void plat_mem_commit(void *ptr, uint64_t size) {
    if (VirtualAlloc(ptr, size, MEM_COMMIT, PAGE_READWRITE) == NULL) {
        perror("plat_mem_commit");
        exit(1);
    }
}

void plat_mem_decommit(void *ptr, uint64_t size) {
    if (VirtualFree(ptr, size, MEM_DECOMMIT) == 0) {
        perror("plat_mem_decommit");
        exit(1);
    }
}
#endif
#endif
