/*
 * Copyright (C) 2026 LamiaAtrium Project
 * HCMUT - CO2018 Operating Systems Lab
 */

/* Global Kernel Declarations
 * This header declares global kernel state and initialization functions.
 * 
 * Purpose:
 * - Provide global access to kernel structures when needed
 * - Declare initialization and cleanup functions
 * - Support statistics and debugging
 */

#ifndef GLOBAL_H
#define GLOBAL_H

#include <stdint.h>

/* Forward declarations */
struct krnl_t;
struct pcb_t;

/**
 * Global kernel statistics
 * These statistics help track system behavior and performance
 */
struct krnl_stats_t {
    uint64_t total_allocs;      /* Total number of memory allocations */
    uint64_t total_frees;       /* Total number of memory frees */
    uint64_t total_reads;       /* Total number of memory reads */
    uint64_t total_writes;      /* Total number of memory writes */
    uint64_t page_faults;       /* Total page faults */
    uint64_t swap_ins;          /* Total swap-in operations */
    uint64_t swap_outs;         /* Total swap-out operations */
    uint64_t total_mem_access;  /* Total memory accesses */
};

/**
 * krnl_stats_init - Initialize kernel statistics
 * 
 * Resets all statistics counters to zero.
 */
void krnl_stats_init(void);

/**
 * krnl_stats_print - Print kernel statistics
 * 
 * Displays current statistics in a human-readable format.
 */
void krnl_stats_print(void);

/**
 * krnl_stats_record_alloc - Record a memory allocation
 */
void krnl_stats_record_alloc(void);

/**
 * krnl_stats_record_free - Record a memory free
 */
void krnl_stats_record_free(void);

/**
 * krnl_stats_record_read - Record a memory read
 */
void krnl_stats_record_read(void);

/**
 * krnl_stats_record_write - Record a memory write
 */
void krnl_stats_record_write(void);

/**
 * krnl_stats_record_page_fault - Record a page fault
 */
void krnl_stats_record_page_fault(void);

/**
 * krnl_stats_record_swap_in - Record a swap-in operation
 */
void krnl_stats_record_swap_in(void);

/**
 * krnl_stats_record_swap_out - Record a swap-out operation
 */
void krnl_stats_record_swap_out(void);

/**
 * krnl_stats_get - Get current kernel statistics
 * 
 * Returns: Pointer to global statistics structure
 */
struct krnl_stats_t* krnl_stats_get(void);

/**
 * krnl_init - Initialize kernel subsystem
 * @krnl: Kernel structure to initialize
 * 
 * This function should be called during system startup to initialize
 * kernel data structures and statistics.
 * 
 * Returns: 0 on success, -1 on failure
 */
int krnl_init(struct krnl_t *krnl);

/**
 * krnl_cleanup - Cleanup kernel resources
 * @krnl: Kernel structure to cleanup
 * 
 * This function should be called during system shutdown to release
 * any resources allocated by the kernel subsystem.
 */
void krnl_cleanup(struct krnl_t *krnl);

/**
 * krnl_debug_print_pcb - Print PCB information for debugging
 * @krnl: Kernel structure
 * @pid: Process ID
 * 
 * Prints detailed information about a process's PCB including:
 * - Process ID and priority
 * - Program counter and registers
 * - Memory regions
 */
void krnl_debug_print_pcb(struct krnl_t *krnl, uint32_t pid);

/**
 * krnl_debug_print_mm - Print memory management info for debugging
 * @krnl: Kernel structure
 * @pid: Process ID
 * 
 * Prints detailed memory management information including:
 * - Virtual memory areas
 * - Page table entries
 * - Free memory regions
 */
void krnl_debug_print_mm(struct krnl_t *krnl, uint32_t pid);

#endif /* GLOBAL_H */
