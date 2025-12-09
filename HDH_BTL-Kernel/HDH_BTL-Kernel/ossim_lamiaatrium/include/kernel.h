/*
 * Copyright (C) 2026 LamiaAtrium Project
 * HCMUT - CO2018 Operating Systems Lab
 */

/* Kernel Space Interface Header
 * This module provides kernel-space operations for memory management
 * with proper separation between user space and kernel space.
 * 
 * Key principles:
 * - User space cannot directly access PCB structures
 * - All PCB access must go through kernel mode via PID
 * - Memory operations use kernel structure (krnl_t) as intermediary
 */

#ifndef KERNEL_H
#define KERNEL_H

#include <stdint.h>

/* Forward declarations - avoid circular dependencies */
struct pcb_t;
struct krnl_t;
struct mm_struct;
struct memphy_struct;
struct vm_area_struct;
struct vm_rg_struct;
struct framephy_struct;

#ifndef OSMM_H
#include "os-mm.h"
#endif

#ifndef COMMON_H
#include "common.h"
#endif

/**
 * krnl_get_pcb_by_pid - Retrieve PCB pointer from kernel structure using PID
 * @krnl: Kernel structure containing process lists
 * @pid: Process ID to search for
 * 
 * This function traverses the kernel's process lists (ready_queue and running_list)
 * to find a process with the matching PID. This is the ONLY approved way to access
 * a PCB from kernel mode - direct PCB passing from user space is prohibited.
 * 
 * Returns: Pointer to PCB if found, NULL otherwise
 */
struct pcb_t* krnl_get_pcb_by_pid(struct krnl_t *krnl, uint32_t pid);

/**
 * krnl_get_mm - Get memory management structure for a process
 * @krnl: Kernel structure
 * @pid: Process ID
 * 
 * Safely retrieves the mm_struct for a process identified by PID.
 * This ensures user space cannot directly access kernel memory structures.
 * 
 * Returns: Pointer to mm_struct if found, NULL otherwise
 */
struct mm_struct* krnl_get_mm(struct krnl_t *krnl, uint32_t pid);

/**
 * krnl_get_mram - Get main RAM physical memory structure for a process
 * @krnl: Kernel structure
 * @pid: Process ID
 * 
 * Returns: Pointer to RAM memphy_struct if found, NULL otherwise
 */
struct memphy_struct* krnl_get_mram(struct krnl_t *krnl, uint32_t pid);

/**
 * krnl_get_active_mswp - Get active swap memory structure for a process
 * @krnl: Kernel structure
 * @pid: Process ID
 * 
 * Returns: Pointer to active swap memphy_struct if found, NULL otherwise
 */
struct memphy_struct* krnl_get_active_mswp(struct krnl_t *krnl, uint32_t pid);

/**
 * krnl_get_mswp_by_id - Get swap memory structure by swap ID
 * @krnl: Kernel structure
 * @pid: Process ID
 * @swp_id: Swap device ID (0 to PAGING_MAX_MMSWP-1)
 * 
 * Returns: Pointer to specified swap memphy_struct if found, NULL otherwise
 */
struct memphy_struct* krnl_get_mswp_by_id(struct krnl_t *krnl, uint32_t pid, uint32_t swp_id);

/**
 * krnl_validate_pid - Check if a PID exists in the kernel
 * @krnl: Kernel structure
 * @pid: Process ID to validate
 * 
 * Returns: 1 if PID is valid, 0 otherwise
 */
int krnl_validate_pid(struct krnl_t *krnl, uint32_t pid);

/**
 * krnl_get_vma_by_num - Get virtual memory area by VM area ID
 * @krnl: Kernel structure
 * @pid: Process ID
 * @vmaid: Virtual memory area ID
 * 
 * Returns: Pointer to vm_area_struct if found, NULL otherwise
 */
struct vm_area_struct* krnl_get_vma_by_num(struct krnl_t *krnl, uint32_t pid, int vmaid);

/**
 * krnl_get_symrg_by_id - Get symbol region by region ID
 * @krnl: Kernel structure
 * @pid: Process ID
 * @rgid: Region ID (symbol table index)
 * 
 * Returns: Pointer to vm_rg_struct if found, NULL otherwise
 */
struct vm_rg_struct* krnl_get_symrg_by_id(struct krnl_t *krnl, uint32_t pid, int rgid);

/**
 * krnl_alloc_for_process - Allocate memory for a process via kernel
 * @krnl: Kernel structure
 * @pid: Process ID
 * @vmaid: Virtual memory area ID
 * @rgid: Region ID for symbol table
 * @size: Size to allocate
 * @alloc_addr: Output parameter for allocated address
 * 
 * This is a kernel-mode wrapper for memory allocation that ensures
 * proper isolation between user and kernel space.
 * 
 * Returns: 0 on success, -1 on failure
 */
int krnl_alloc_for_process(struct krnl_t *krnl, uint32_t pid, int vmaid, 
                           int rgid, addr_t size, addr_t *alloc_addr);

/**
 * krnl_free_for_process - Free memory for a process via kernel
 * @krnl: Kernel structure
 * @pid: Process ID
 * @vmaid: Virtual memory area ID
 * @rgid: Region ID for symbol table
 * 
 * Returns: 0 on success, -1 on failure
 */
int krnl_free_for_process(struct krnl_t *krnl, uint32_t pid, int vmaid, int rgid);

/**
 * krnl_read_for_process - Read memory for a process via kernel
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
                          int rgid, addr_t offset, BYTE *data);

/**
 * krnl_write_for_process - Write memory for a process via kernel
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
                           int rgid, addr_t offset, BYTE value);

/**
 * krnl_pte_set_fpn - Set frame page number in page table entry
 * @krnl: Kernel structure
 * @pid: Process ID
 * @pgn: Page number
 * @fpn: Frame page number
 * 
 * Returns: 0 on success, -1 on failure
 */
int krnl_pte_set_fpn(struct krnl_t *krnl, uint32_t pid, addr_t pgn, addr_t fpn);

/**
 * krnl_pte_set_swap - Set swap information in page table entry
 * @krnl: Kernel structure
 * @pid: Process ID
 * @pgn: Page number
 * @swptyp: Swap type
 * @swpoff: Swap offset
 * 
 * Returns: 0 on success, -1 on failure
 */
int krnl_pte_set_swap(struct krnl_t *krnl, uint32_t pid, addr_t pgn, 
                      int swptyp, addr_t swpoff);

/**
 * krnl_pte_get_entry - Get page table entry value
 * @krnl: Kernel structure
 * @pid: Process ID
 * @pgn: Page number
 * 
 * Returns: PTE value, or 0 on error
 */
uint32_t krnl_pte_get_entry(struct krnl_t *krnl, uint32_t pid, addr_t pgn);

/**
 * krnl_pte_set_entry - Set page table entry value
 * @krnl: Kernel structure
 * @pid: Process ID
 * @pgn: Page number
 * @pte_val: PTE value to set
 * 
 * Returns: 0 on success, -1 on failure
 */
int krnl_pte_set_entry(struct krnl_t *krnl, uint32_t pid, addr_t pgn, uint32_t pte_val);

#ifdef MM64
/**
 * krnl_get_pd_from_address - Parse 64-bit address to page directory levels
 * @addr: Virtual address
 * @pgd: Output page global directory
 * @p4d: Output page level 4 directory
 * @pud: Output page upper directory
 * @pmd: Output page middle directory
 * @pt: Output page table
 * 
 * For 64-bit systems, this parses a virtual address into 5-level paging components.
 * 
 * Returns: 0 on success, -1 on failure
 */
int krnl_get_pd_from_address(addr_t addr, addr_t* pgd, addr_t* p4d, 
                             addr_t* pud, addr_t* pmd, addr_t* pt);

/**
 * krnl_get_pd_from_pagenum - Parse page number to page directory levels
 * @pgn: Page number
 * @pgd: Output page global directory
 * @p4d: Output page level 4 directory
 * @pud: Output page upper directory
 * @pmd: Output page middle directory
 * @pt: Output page table
 * 
 * Returns: 0 on success, -1 on failure
 */
int krnl_get_pd_from_pagenum(addr_t pgn, addr_t* pgd, addr_t* p4d, 
                             addr_t* pud, addr_t* pmd, addr_t* pt);
#endif

#endif /* KERNEL_H */
