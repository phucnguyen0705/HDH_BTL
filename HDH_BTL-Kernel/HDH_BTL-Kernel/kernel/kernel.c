/*
 * Copyright (C) 2026 LamiaAtrium Project
 * HCMUT - CO2018 Operating Systems Lab
 */

/* Kernel Space Implementation
 * This module implements kernel-space operations for memory management
 * with proper separation between user space and kernel space.
 * 
 * Design principles:
 * - PCBs are accessed only through PID traversal
 * - The running_list is treated as a list, not a queue
 * - All memory operations go through kernel structure
 * - Thread-safe operations with proper locking
 */

#include "kernel.h"
#include "queue.h"
#include "mm.h"
#include "mm64.h"
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

/* Mutex for kernel operations - ensures thread safety in multi-CPU environment */
static pthread_mutex_t krnl_lock = PTHREAD_MUTEX_INITIALIZER;

/**
 * krnl_get_pcb_by_pid - Retrieve PCB pointer from kernel structure using PID
 * 
 * This function searches both the ready_queue and running_list for a process
 * with the matching PID. According to the project requirements, running_list
 * is a LIST not a QUEUE, so we traverse it accordingly.
 * 
 * @krnl: Kernel structure containing process lists
 * @pid: Process ID to search for
 * 
 * Returns: Pointer to PCB if found, NULL otherwise
 */
struct pcb_t* krnl_get_pcb_by_pid(struct krnl_t *krnl, uint32_t pid)
{
    if (krnl == NULL) {
        return NULL;
    }

    pthread_mutex_lock(&krnl_lock);

    /* Search in ready_queue */
    if (krnl->ready_queue != NULL) {
        for (int i = 0; i < krnl->ready_queue->size; i++) {
            struct pcb_t *proc = krnl->ready_queue->proc[i];
            if (proc != NULL && proc->pid == pid) {
                pthread_mutex_unlock(&krnl_lock);
                return proc;
            }
        }
    }

    /* Search in running_list - NOTE: this is a list, not a queue */
    if (krnl->running_list != NULL) {
        for (int i = 0; i < krnl->running_list->size; i++) {
            struct pcb_t *proc = krnl->running_list->proc[i];
            if (proc != NULL && proc->pid == pid) {
                pthread_mutex_unlock(&krnl_lock);
                return proc;
            }
        }
    }

#ifdef MLQ_SCHED
    /* Search in MLQ ready queue if MLQ scheduling is enabled */
    if (krnl->mlq_ready_queue != NULL) {
        for (int i = 0; i < krnl->mlq_ready_queue->size; i++) {
            struct pcb_t *proc = krnl->mlq_ready_queue->proc[i];
            if (proc != NULL && proc->pid == pid) {
                pthread_mutex_unlock(&krnl_lock);
                return proc;
            }
        }
    }
#endif

    pthread_mutex_unlock(&krnl_lock);
    return NULL;
}

/**
 * krnl_validate_pid - Check if a PID exists in the kernel
 * 
 * @krnl: Kernel structure
 * @pid: Process ID to validate
 * 
 * Returns: 1 if PID is valid and exists, 0 otherwise
 */
int krnl_validate_pid(struct krnl_t *krnl, uint32_t pid)
{
    struct pcb_t *proc = krnl_get_pcb_by_pid(krnl, pid);
    return (proc != NULL) ? 1 : 0;
}

/**
 * krnl_get_mm - Get memory management structure for a process
 * 
 * This safely retrieves the mm_struct for a process identified by PID,
 * ensuring user space cannot directly access kernel memory structures.
 * 
 * @krnl: Kernel structure
 * @pid: Process ID
 * 
 * Returns: Pointer to mm_struct if found, NULL otherwise
 */
struct mm_struct* krnl_get_mm(struct krnl_t *krnl, uint32_t pid)
{
    if (krnl == NULL) {
        return NULL;
    }

#ifdef MM_PAGING
    /* In paging mode, mm is stored in kernel structure */
    struct pcb_t *proc = krnl_get_pcb_by_pid(krnl, pid);
    if (proc == NULL) {
        return NULL;
    }
    
    return krnl->mm;
#else
    /* Without paging, return NULL */
    return NULL;
#endif
}

/**
 * krnl_get_mram - Get main RAM physical memory structure for a process
 * 
 * @krnl: Kernel structure
 * @pid: Process ID
 * 
 * Returns: Pointer to RAM memphy_struct if found, NULL otherwise
 */
struct memphy_struct* krnl_get_mram(struct krnl_t *krnl, uint32_t pid)
{
    if (krnl == NULL) {
        return NULL;
    }

#ifdef MM_PAGING
    struct pcb_t *proc = krnl_get_pcb_by_pid(krnl, pid);
    if (proc == NULL) {
        return NULL;
    }
    
    return krnl->mram;
#else
    return NULL;
#endif
}

/**
 * krnl_get_active_mswp - Get active swap memory structure for a process
 * 
 * @krnl: Kernel structure
 * @pid: Process ID
 * 
 * Returns: Pointer to active swap memphy_struct if found, NULL otherwise
 */
struct memphy_struct* krnl_get_active_mswp(struct krnl_t *krnl, uint32_t pid)
{
    if (krnl == NULL) {
        return NULL;
    }

#ifdef MM_PAGING
    struct pcb_t *proc = krnl_get_pcb_by_pid(krnl, pid);
    if (proc == NULL) {
        return NULL;
    }
    
    return krnl->active_mswp;
#else
    return NULL;
#endif
}

/**
 * krnl_get_mswp_by_id - Get swap memory structure by swap ID
 * 
 * @krnl: Kernel structure
 * @pid: Process ID
 * @swp_id: Swap device ID (0 to PAGING_MAX_MMSWP-1)
 * 
 * Returns: Pointer to specified swap memphy_struct if found, NULL otherwise
 */
struct memphy_struct* krnl_get_mswp_by_id(struct krnl_t *krnl, uint32_t pid, uint32_t swp_id)
{
    if (krnl == NULL) {
        return NULL;
    }

#ifdef MM_PAGING
    if (swp_id >= PAGING_MAX_MMSWP) {
        return NULL;
    }
    
    struct pcb_t *proc = krnl_get_pcb_by_pid(krnl, pid);
    if (proc == NULL) {
        return NULL;
    }
    
    if (krnl->mswp == NULL) {
        return NULL;
    }
    
    return krnl->mswp[swp_id];
#else
    return NULL;
#endif
}

/**
 * krnl_get_vma_by_num - Get virtual memory area by VM area ID
 * 
 * @krnl: Kernel structure
 * @pid: Process ID
 * @vmaid: Virtual memory area ID
 * 
 * Returns: Pointer to vm_area_struct if found, NULL otherwise
 */
struct vm_area_struct* krnl_get_vma_by_num(struct krnl_t *krnl, uint32_t pid, int vmaid)
{
    struct mm_struct *mm = krnl_get_mm(krnl, pid);
    if (mm == NULL) {
        return NULL;
    }

    struct vm_area_struct *vma = mm->mmap;
    while (vma != NULL) {
        if (vma->vm_id == (unsigned long)vmaid) {
            return vma;
        }
        vma = vma->vm_next;
    }

    return NULL;
}

/**
 * krnl_get_symrg_by_id - Get symbol region by region ID
 * 
 * @krnl: Kernel structure
 * @pid: Process ID
 * @rgid: Region ID (symbol table index)
 * 
 * Returns: Pointer to vm_rg_struct if found, NULL otherwise
 */
struct vm_rg_struct* krnl_get_symrg_by_id(struct krnl_t *krnl, uint32_t pid, int rgid)
{
    if (rgid < 0 || rgid >= PAGING_MAX_SYMTBL_SZ) {
        return NULL;
    }

    struct mm_struct *mm = krnl_get_mm(krnl, pid);
    if (mm == NULL) {
        return NULL;
    }

    return &mm->symrgtbl[rgid];
}

/**
 * krnl_alloc_for_process - Allocate memory for a process via kernel
 * 
 * This is a kernel-mode wrapper for memory allocation that ensures
 * proper isolation between user and kernel space. It validates the PID
 * before performing any operations.
 * 
 * @krnl: Kernel structure
 * @pid: Process ID
 * @vmaid: Virtual memory area ID
 * @rgid: Region ID for symbol table
 * @size: Size to allocate
 * @alloc_addr: Output parameter for allocated address
 * 
 * Returns: 0 on success, -1 on failure
 */
int krnl_alloc_for_process(struct krnl_t *krnl, uint32_t pid, int vmaid, 
                           int rgid, addr_t size, addr_t *alloc_addr)
{
    struct pcb_t *proc = krnl_get_pcb_by_pid(krnl, pid);
    if (proc == NULL) {
        printf("[KERNEL ERROR] Invalid PID %u in krnl_alloc_for_process\n", pid);
        return -1;
    }

    /* Call the underlying __alloc function with validated PCB */
    return __alloc(proc, vmaid, rgid, size, alloc_addr);
}

/**
 * krnl_free_for_process - Free memory for a process via kernel
 * 
 * @krnl: Kernel structure
 * @pid: Process ID
 * @vmaid: Virtual memory area ID
 * @rgid: Region ID for symbol table
 * 
 * Returns: 0 on success, -1 on failure
 */
int krnl_free_for_process(struct krnl_t *krnl, uint32_t pid, int vmaid, int rgid)
{
    struct pcb_t *proc = krnl_get_pcb_by_pid(krnl, pid);
    if (proc == NULL) {
        printf("[KERNEL ERROR] Invalid PID %u in krnl_free_for_process\n", pid);
        return -1;
    }

    /* Call the underlying __free function with validated PCB */
    return __free(proc, vmaid, rgid);
}

/**
 * krnl_read_for_process - Read memory for a process via kernel
 * 
 * @krnl: Kernel structure
 * @pid: Process ID
 * @vmaid: Virtual memory area ID
 * @rgid: Region ID
 * @offset: Offset within region
 * @data: Output parameter for read data
 * 
 * Returns: 0 on success, -1 on failure
 */
int krnl_read_for_process(struct krnl_t *krnl, uint32_t pid, int vmaid, 
                          int rgid, addr_t offset, BYTE *data)
{
    struct pcb_t *proc = krnl_get_pcb_by_pid(krnl, pid);
    if (proc == NULL) {
        printf("[KERNEL ERROR] Invalid PID %u in krnl_read_for_process\n", pid);
        return -1;
    }

    /* Call the underlying __read function with validated PCB */
    return __read(proc, vmaid, rgid, offset, data);
}

/**
 * krnl_write_for_process - Write memory for a process via kernel
 * 
 * @krnl: Kernel structure
 * @pid: Process ID
 * @vmaid: Virtual memory area ID
 * @rgid: Region ID
 * @offset: Offset within region
 * @value: Value to write
 * 
 * Returns: 0 on success, -1 on failure
 */
int krnl_write_for_process(struct krnl_t *krnl, uint32_t pid, int vmaid, 
                           int rgid, addr_t offset, BYTE value)
{
    struct pcb_t *proc = krnl_get_pcb_by_pid(krnl, pid);
    if (proc == NULL) {
        printf("[KERNEL ERROR] Invalid PID %u in krnl_write_for_process\n", pid);
        return -1;
    }

    /* Call the underlying __write function with validated PCB */
    return __write(proc, vmaid, rgid, offset, value);
}

/**
 * krnl_pte_set_fpn - Set frame page number in page table entry
 * 
 * @krnl: Kernel structure
 * @pid: Process ID
 * @pgn: Page number
 * @fpn: Frame page number
 * 
 * Returns: 0 on success, -1 on failure
 */
int krnl_pte_set_fpn(struct krnl_t *krnl, uint32_t pid, addr_t pgn, addr_t fpn)
{
    struct pcb_t *proc = krnl_get_pcb_by_pid(krnl, pid);
    if (proc == NULL) {
        printf("[KERNEL ERROR] Invalid PID %u in krnl_pte_set_fpn\n", pid);
        return -1;
    }

    return pte_set_fpn(proc, pgn, fpn);
}

/**
 * krnl_pte_set_swap - Set swap information in page table entry
 * 
 * @krnl: Kernel structure
 * @pid: Process ID
 * @pgn: Page number
 * @swptyp: Swap type
 * @swpoff: Swap offset
 * 
 * Returns: 0 on success, -1 on failure
 */
int krnl_pte_set_swap(struct krnl_t *krnl, uint32_t pid, addr_t pgn, 
                      int swptyp, addr_t swpoff)
{
    struct pcb_t *proc = krnl_get_pcb_by_pid(krnl, pid);
    if (proc == NULL) {
        printf("[KERNEL ERROR] Invalid PID %u in krnl_pte_set_swap\n", pid);
        return -1;
    }

    return pte_set_swap(proc, pgn, swptyp, swpoff);
}

/**
 * krnl_pte_get_entry - Get page table entry value
 * 
 * @krnl: Kernel structure
 * @pid: Process ID
 * @pgn: Page number
 * 
 * Returns: PTE value, or 0 on error
 */
uint32_t krnl_pte_get_entry(struct krnl_t *krnl, uint32_t pid, addr_t pgn)
{
    struct pcb_t *proc = krnl_get_pcb_by_pid(krnl, pid);
    if (proc == NULL) {
        printf("[KERNEL ERROR] Invalid PID %u in krnl_pte_get_entry\n", pid);
        return 0;
    }

    return pte_get_entry(proc, pgn);
}

/**
 * krnl_pte_set_entry - Set page table entry value
 * 
 * @krnl: Kernel structure
 * @pid: Process ID
 * @pgn: Page number
 * @pte_val: PTE value to set
 * 
 * Returns: 0 on success, -1 on failure
 */
int krnl_pte_set_entry(struct krnl_t *krnl, uint32_t pid, addr_t pgn, uint32_t pte_val)
{
    struct pcb_t *proc = krnl_get_pcb_by_pid(krnl, pid);
    if (proc == NULL) {
        printf("[KERNEL ERROR] Invalid PID %u in krnl_pte_set_entry\n", pid);
        return -1;
    }

    return pte_set_entry(proc, pgn, pte_val);
}

#ifdef MM64
/**
 * krnl_get_pd_from_address - Parse 64-bit address to page directory levels
 * 
 * For 64-bit systems, this parses a virtual address into 5-level paging components:
 * PGD (Page Global Directory) -> P4D (Page Level 4) -> PUD (Page Upper Directory) 
 * -> PMD (Page Middle Directory) -> PT (Page Table)
 * 
 * @addr: Virtual address
 * @pgd: Output page global directory index
 * @p4d: Output page level 4 directory index
 * @pud: Output page upper directory index
 * @pmd: Output page middle directory index
 * @pt: Output page table index
 * 
 * Returns: 0 on success, -1 on failure
 */
int krnl_get_pd_from_address(addr_t addr, addr_t* pgd, addr_t* p4d, 
                             addr_t* pud, addr_t* pmd, addr_t* pt)
{
    return get_pd_from_address(addr, pgd, p4d, pud, pmd, pt);
}

/**
 * krnl_get_pd_from_pagenum - Parse page number to page directory levels
 * 
 * Similar to krnl_get_pd_from_address but takes a page number instead of
 * a full virtual address.
 * 
 * @pgn: Page number
 * @pgd: Output page global directory index
 * @p4d: Output page level 4 directory index
 * @pud: Output page upper directory index
 * @pmd: Output page middle directory index
 * @pt: Output page table index
 * 
 * Returns: 0 on success, -1 on failure
 */
int krnl_get_pd_from_pagenum(addr_t pgn, addr_t* pgd, addr_t* p4d, 
                             addr_t* pud, addr_t* pmd, addr_t* pt)
{
    return get_pd_from_pagenum(pgn, pgd, p4d, pud, pmd, pt);
}
#endif
