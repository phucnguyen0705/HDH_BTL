/*
 * Copyright (C) 2026 LamiaAtrium Project
 * HCMUT - CO2018 Operating Systems Lab
 */

/* Global Kernel Implementation
 * This module implements global kernel state management and utilities.
 */

#include "global.h"
#include "kernel.h"
#include "common.h"
#include "os-mm.h"
#include <stdio.h>
#include <string.h>
#include <pthread.h>

/* Global kernel statistics */
static struct krnl_stats_t g_krnl_stats;

/* Mutex for statistics updates */
static pthread_mutex_t stats_lock = PTHREAD_MUTEX_INITIALIZER;

/**
 * krnl_stats_init - Initialize kernel statistics
 * 
 * Resets all statistics counters to zero.
 */
void krnl_stats_init(void)
{
    pthread_mutex_lock(&stats_lock);
    memset(&g_krnl_stats, 0, sizeof(struct krnl_stats_t));
    pthread_mutex_unlock(&stats_lock);
}

/**
 * krnl_stats_print - Print kernel statistics
 * 
 * Displays current statistics in a human-readable format.
 */
void krnl_stats_print(void)
{
    pthread_mutex_lock(&stats_lock);
    
    printf("\n========== Kernel Statistics ==========\n");
    printf("Memory Operations:\n");
    printf("  Total Allocations:   %llu\n", (unsigned long long)g_krnl_stats.total_allocs);
    printf("  Total Frees:         %llu\n", (unsigned long long)g_krnl_stats.total_frees);
    printf("  Total Reads:         %llu\n", (unsigned long long)g_krnl_stats.total_reads);
    printf("  Total Writes:        %llu\n", (unsigned long long)g_krnl_stats.total_writes);
    printf("\nPaging Statistics:\n");
    printf("  Page Faults:         %llu\n", (unsigned long long)g_krnl_stats.page_faults);
    printf("  Swap-In Operations:  %llu\n", (unsigned long long)g_krnl_stats.swap_ins);
    printf("  Swap-Out Operations: %llu\n", (unsigned long long)g_krnl_stats.swap_outs);
    printf("\nTotal Memory Accesses: %llu\n", (unsigned long long)g_krnl_stats.total_mem_access);
    printf("=======================================\n\n");
    
    pthread_mutex_unlock(&stats_lock);
}

/**
 * krnl_stats_record_alloc - Record a memory allocation
 */
void krnl_stats_record_alloc(void)
{
    pthread_mutex_lock(&stats_lock);
    g_krnl_stats.total_allocs++;
    pthread_mutex_unlock(&stats_lock);
}

/**
 * krnl_stats_record_free - Record a memory free
 */
void krnl_stats_record_free(void)
{
    pthread_mutex_lock(&stats_lock);
    g_krnl_stats.total_frees++;
    pthread_mutex_unlock(&stats_lock);
}

/**
 * krnl_stats_record_read - Record a memory read
 */
void krnl_stats_record_read(void)
{
    pthread_mutex_lock(&stats_lock);
    g_krnl_stats.total_reads++;
    g_krnl_stats.total_mem_access++;
    pthread_mutex_unlock(&stats_lock);
}

/**
 * krnl_stats_record_write - Record a memory write
 */
void krnl_stats_record_write(void)
{
    pthread_mutex_lock(&stats_lock);
    g_krnl_stats.total_writes++;
    g_krnl_stats.total_mem_access++;
    pthread_mutex_unlock(&stats_lock);
}

/**
 * krnl_stats_record_page_fault - Record a page fault
 */
void krnl_stats_record_page_fault(void)
{
    pthread_mutex_lock(&stats_lock);
    g_krnl_stats.page_faults++;
    pthread_mutex_unlock(&stats_lock);
}

/**
 * krnl_stats_record_swap_in - Record a swap-in operation
 */
void krnl_stats_record_swap_in(void)
{
    pthread_mutex_lock(&stats_lock);
    g_krnl_stats.swap_ins++;
    pthread_mutex_unlock(&stats_lock);
}

/**
 * krnl_stats_record_swap_out - Record a swap-out operation
 */
void krnl_stats_record_swap_out(void)
{
    pthread_mutex_lock(&stats_lock);
    g_krnl_stats.swap_outs++;
    pthread_mutex_unlock(&stats_lock);
}

/**
 * krnl_stats_get - Get current kernel statistics
 * 
 * Returns: Pointer to global statistics structure
 */
struct krnl_stats_t* krnl_stats_get(void)
{
    return &g_krnl_stats;
}

/**
 * krnl_init - Initialize kernel subsystem
 * @krnl: Kernel structure to initialize
 * 
 * This function initializes kernel data structures and statistics.
 * 
 * Returns: 0 on success, -1 on failure
 */
int krnl_init(struct krnl_t *krnl)
{
    if (krnl == NULL) {
        printf("[KERNEL ERROR] krnl_init: NULL kernel structure\n");
        return -1;
    }

    /* Initialize statistics */
    krnl_stats_init();

    printf("[KERNEL] Kernel subsystem initialized successfully\n");
    printf("[KERNEL] User/Kernel space separation enabled\n");
    printf("[KERNEL] PCB access via PID traversal only\n");
#ifdef MM64
    printf("[KERNEL] 64-bit memory mode enabled\n");
#else
    printf("[KERNEL] 32-bit memory mode enabled\n");
#endif
#ifdef MM_PAGING
    printf("[KERNEL] Paging-based memory management enabled\n");
#endif

    return 0;
}

/**
 * krnl_cleanup - Cleanup kernel resources
 * @krnl: Kernel structure to cleanup
 * 
 * This function releases resources and prints final statistics.
 */
void krnl_cleanup(struct krnl_t *krnl)
{
    if (krnl == NULL) {
        return;
    }

    printf("[KERNEL] Kernel subsystem cleanup initiated\n");
    
    /* Print final statistics */
    krnl_stats_print();
    
    printf("[KERNEL] Kernel subsystem cleanup completed\n");
}

/**
 * krnl_debug_print_pcb - Print PCB information for debugging
 * @krnl: Kernel structure
 * @pid: Process ID
 * 
 * Prints detailed information about a process's PCB.
 */
void krnl_debug_print_pcb(struct krnl_t *krnl, uint32_t pid)
{
    struct pcb_t *proc = krnl_get_pcb_by_pid(krnl, pid);
    if (proc == NULL) {
        printf("[KERNEL DEBUG] PCB not found for PID %u\n", pid);
        return;
    }

    printf("\n========== PCB Debug Info (PID %u) ==========\n", pid);
    printf("Priority:         %u\n", proc->priority);
    printf("Program Counter:  %u\n", proc->pc);
    printf("Break Pointer:    "FORMAT_ADDR"\n", proc->bp);
    printf("Path:             %s\n", proc->path);
    
#ifdef MLQ_SCHED
    printf("Runtime Priority: %u\n", proc->prio);
#endif

    printf("\nRegisters:\n");
    for (int i = 0; i < 10; i++) {
        printf("  regs[%d]: "FORMAT_ADDR"\n", i, proc->regs[i]);
    }
    
    printf("============================================\n\n");
}

/**
 * krnl_debug_print_mm - Print memory management info for debugging
 * @krnl: Kernel structure
 * @pid: Process ID
 * 
 * Prints detailed memory management information.
 */
void krnl_debug_print_mm(struct krnl_t *krnl, uint32_t pid)
{
    struct mm_struct *mm = krnl_get_mm(krnl, pid);
    if (mm == NULL) {
        printf("[KERNEL DEBUG] MM not found for PID %u\n", pid);
        return;
    }

    printf("\n========== MM Debug Info (PID %u) ==========\n", pid);
    
    /* Print virtual memory areas */
    printf("Virtual Memory Areas:\n");
    struct vm_area_struct *vma = mm->mmap;
    int vma_count = 0;
    while (vma != NULL) {
        printf("  VMA %d: ID=%lu, Start="FORMAT_ADDR", End="FORMAT_ADDR", SBRK="FORMAT_ADDR"\n",
               vma_count++, vma->vm_id, vma->vm_start, vma->vm_end, vma->sbrk);
        
        /* Print free regions */
        if (vma->vm_freerg_list != NULL) {
            printf("    Free Regions:\n");
            struct vm_rg_struct *rg = vma->vm_freerg_list;
            int rg_count = 0;
            while (rg != NULL && rg_count < 10) {  /* Limit output */
                printf("      Region %d: "FORMAT_ADDR" - "FORMAT_ADDR"\n",
                       rg_count++, rg->rg_start, rg->rg_end);
                rg = rg->rg_next;
            }
        }
        
        vma = vma->vm_next;
    }
    
    /* Print symbol table regions */
    printf("\nSymbol Table Regions:\n");
    for (int i = 0; i < PAGING_MAX_SYMTBL_SZ; i++) {
        if (mm->symrgtbl[i].rg_start != 0 || mm->symrgtbl[i].rg_end != 0) {
            printf("  Symbol %d: "FORMAT_ADDR" - "FORMAT_ADDR"\n",
                   i, mm->symrgtbl[i].rg_start, mm->symrgtbl[i].rg_end);
        }
    }
    
    /* Print FIFO page list */
    printf("\nFIFO Page List:\n");
    struct pgn_t *pgn = mm->fifo_pgn;
    int pgn_count = 0;
    while (pgn != NULL && pgn_count < 20) {  /* Limit output */
        printf("  Page %d: "FORMAT_ADDR"\n", pgn_count++, pgn->pgn);
        pgn = pgn->pg_next;
    }
    if (pgn != NULL) {
        printf("  ... (more pages not shown)\n");
    }
    
    printf("============================================\n\n");
}
