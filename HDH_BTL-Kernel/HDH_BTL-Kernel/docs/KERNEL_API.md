# Kernel API Quick Reference Guide

## Overview

This guide provides quick reference for using the LamiaAtrium kernel space API.

## Core Principles

1. **Never pass PCB directly** - Always use PID
2. **Use kernel functions** - Access through `krnl_t` structure
3. **Thread-safe operations** - All functions are mutex-protected
4. **Validate before use** - Check return values and NULL pointers

## Function Categories

### 1. Process Management

#### Get PCB by PID

```c
struct pcb_t* krnl_get_pcb_by_pid(struct krnl_t *krnl, uint32_t pid);
// Returns: PCB pointer or NULL if not found
// Use: Internal kernel operations only
```

#### Validate PID

```c
int krnl_validate_pid(struct krnl_t *krnl, uint32_t pid);
// Returns: 1 if valid, 0 if invalid
// Use: Before performing operations on a PID
```

### 2. Memory Structure Access

#### Get Memory Management Structure

```c
struct mm_struct* krnl_get_mm(struct krnl_t *krnl, uint32_t pid);
// Returns: mm_struct pointer or NULL
// Use: Access virtual memory areas and page tables
```

#### Get RAM Structure

```c
struct memphy_struct* krnl_get_mram(struct krnl_t *krnl, uint32_t pid);
// Returns: RAM memphy_struct or NULL
// Use: Physical memory operations
```

#### Get Active Swap

```c
struct memphy_struct* krnl_get_active_mswp(struct krnl_t *krnl, uint32_t pid);
// Returns: Active swap memphy_struct or NULL
// Use: Swap operations
```

#### Get Swap by ID

```c
struct memphy_struct* krnl_get_mswp_by_id(struct krnl_t *krnl, uint32_t pid, 
                                          uint32_t swp_id);
// Returns: Specified swap memphy_struct or NULL
// Use: Multiple swap device management
```

### 3. Virtual Memory Management

#### Get VMA by Number

```c
struct vm_area_struct* krnl_get_vma_by_num(struct krnl_t *krnl, uint32_t pid, 
                                           int vmaid);
// Returns: vm_area_struct pointer or NULL
// Use: Access specific virtual memory area
```

#### Get Symbol Region

```c
struct vm_rg_struct* krnl_get_symrg_by_id(struct krnl_t *krnl, uint32_t pid, 
                                          int rgid);
// Returns: vm_rg_struct pointer or NULL
// Use: Access symbol table regions (variable storage)
```

### 4. Memory Operations

#### Allocate Memory

```c
int krnl_alloc_for_process(struct krnl_t *krnl, uint32_t pid, int vmaid, 
                           int rgid, addr_t size, addr_t *alloc_addr);
// Returns: 0 on success, -1 on failure
// Use: Allocate memory region for a process
// Example:
addr_t addr;
if (krnl_alloc_for_process(krnl, pid, 0, 5, 1024, &addr) == 0) {
    printf("Allocated at: %llx\n", addr);
}
```

#### Free Memory

```c
int krnl_free_for_process(struct krnl_t *krnl, uint32_t pid, int vmaid, int rgid);
// Returns: 0 on success, -1 on failure
// Use: Free previously allocated memory region
// Example:
if (krnl_free_for_process(krnl, pid, 0, 5) == 0) {
    printf("Memory freed successfully\n");
}
```

#### Read Memory

```c
int krnl_read_for_process(struct krnl_t *krnl, uint32_t pid, int vmaid, 
                          int rgid, addr_t offset, BYTE *data);
// Returns: 0 on success, -1 on failure
// Use: Read byte from memory region
// Example:
BYTE value;
if (krnl_read_for_process(krnl, pid, 0, 5, 100, &value) == 0) {
    printf("Read value: %d\n", value);
}
```

#### Write Memory

```c
int krnl_write_for_process(struct krnl_t *krnl, uint32_t pid, int vmaid, 
                           int rgid, addr_t offset, BYTE value);
// Returns: 0 on success, -1 on failure
// Use: Write byte to memory region
// Example:
if (krnl_write_for_process(krnl, pid, 0, 5, 100, 0xFF) == 0) {
    printf("Write successful\n");
}
```

### 5. Page Table Operations

#### Set Frame Page Number

```c
int krnl_pte_set_fpn(struct krnl_t *krnl, uint32_t pid, addr_t pgn, addr_t fpn);
// Returns: 0 on success, -1 on failure
// Use: Map virtual page to physical frame
// Example:
krnl_pte_set_fpn(krnl, pid, 10, 5); // Map page 10 to frame 5
```

#### Set Swap Information

```c
int krnl_pte_set_swap(struct krnl_t *krnl, uint32_t pid, addr_t pgn, 
                      int swptyp, addr_t swpoff);
// Returns: 0 on success, -1 on failure
// Use: Mark page as swapped out
// Example:
krnl_pte_set_swap(krnl, pid, 10, 0, 100); // Page 10 swapped to offset 100
```

#### Get Page Table Entry

```c
uint32_t krnl_pte_get_entry(struct krnl_t *krnl, uint32_t pid, addr_t pgn);
// Returns: PTE value, or 0 on error
// Use: Read complete PTE for inspection
```

#### Set Page Table Entry

```c
int krnl_pte_set_entry(struct krnl_t *krnl, uint32_t pid, addr_t pgn, 
                       uint32_t pte_val);
// Returns: 0 on success, -1 on failure
// Use: Set complete PTE value
```

### 6. 64-bit Multi-level Paging (MM64 only)

#### Parse Address to Directory Levels

```c
int krnl_get_pd_from_address(addr_t addr, addr_t* pgd, addr_t* p4d, 
                             addr_t* pud, addr_t* pmd, addr_t* pt);
// Returns: 0 on success, -1 on failure
// Use: Parse 64-bit address to 5-level page directory indices
// Example:
addr_t pgd, p4d, pud, pmd, pt;
krnl_get_pd_from_address(0x123456789ABCDEF, &pgd, &p4d, &pud, &pmd, &pt);
```

#### Parse Page Number to Directory Levels

```c
int krnl_get_pd_from_pagenum(addr_t pgn, addr_t* pgd, addr_t* p4d, 
                             addr_t* pud, addr_t* pmd, addr_t* pt);
// Returns: 0 on success, -1 on failure
// Use: Parse page number to directory indices
```

### 7. Statistics Functions

#### Initialize Statistics

```c
void krnl_stats_init(void);
// Use: Call at system startup
```

#### Record Operations

```c
void krnl_stats_record_alloc(void);      // Record allocation
void krnl_stats_record_free(void);       // Record free
void krnl_stats_record_read(void);       // Record read
void krnl_stats_record_write(void);      // Record write
void krnl_stats_record_page_fault(void); // Record page fault
void krnl_stats_record_swap_in(void);    // Record swap-in
void krnl_stats_record_swap_out(void);   // Record swap-out
```

#### Print Statistics

```c
void krnl_stats_print(void);
// Use: Call to display current statistics
```

#### Get Statistics Structure

```c
struct krnl_stats_t* krnl_stats_get(void);
// Returns: Pointer to global statistics
// Use: Access statistics programmatically
```

### 8. Initialization and Cleanup

#### Initialize Kernel

```c
int krnl_init(struct krnl_t *krnl);
// Returns: 0 on success, -1 on failure
// Use: Call once at system startup
```

#### Cleanup Kernel

```c
void krnl_cleanup(struct krnl_t *krnl);
// Use: Call at system shutdown
```

### 9. Debug Functions

#### Print PCB Debug Info

```c
void krnl_debug_print_pcb(struct krnl_t *krnl, uint32_t pid);
// Use: Display process information for debugging
```

#### Print Memory Debug Info

```c
void krnl_debug_print_mm(struct krnl_t *krnl, uint32_t pid);
// Use: Display memory management info for debugging
```

## Common Usage Patterns

### Pattern 1: Allocate and Write Memory

```c
// Validate PID
if (!krnl_validate_pid(krnl, pid)) {
    printf("Invalid PID\n");
    return -1;
}

// Allocate memory
addr_t addr;
if (krnl_alloc_for_process(krnl, pid, 0, reg_id, size, &addr) != 0) {
    printf("Allocation failed\n");
    return -1;
}

// Write data
for (int i = 0; i < size; i++) {
    krnl_write_for_process(krnl, pid, 0, reg_id, i, data[i]);
}

// Record statistics
krnl_stats_record_alloc();
```

### Pattern 2: Read and Validate Memory

```c
// Get symbol region
struct vm_rg_struct *rg = krnl_get_symrg_by_id(krnl, pid, reg_id);
if (rg == NULL || rg->rg_start == 0) {
    printf("Region not allocated\n");
    return -1;
}

// Read data
BYTE data;
if (krnl_read_for_process(krnl, pid, 0, reg_id, offset, &data) == 0) {
    printf("Data: 0x%02X\n", data);
    krnl_stats_record_read();
}
```

### Pattern 3: System Call Implementation

```c
int __sys_myhandler(struct krnl_t *krnl, uint32_t pid, struct sc_regs *regs)
{
    // Extract arguments
    addr_t size = regs->a1;
    uint32_t reg_id = regs->a2;
    
    // Validate PID (never pass PCB directly)
    if (!krnl_validate_pid(krnl, pid)) {
        return -1;
    }
    
    // Perform operation via kernel
    addr_t addr;
    int result = krnl_alloc_for_process(krnl, pid, 0, reg_id, size, &addr);
    
    // Record statistics
    if (result == 0) {
        krnl_stats_record_alloc();
    }
    
    return result;
}
```

### Pattern 4: Page Fault Handling

```c
// Page fault occurred for page pgn
krnl_stats_record_page_fault();

// Find free frame
addr_t fpn = find_free_frame();

// Map page to frame
if (krnl_pte_set_fpn(krnl, pid, pgn, fpn) == 0) {
    printf("Page mapped successfully\n");
}
```

### Pattern 5: Swap Operations

```c
// Swap out page
addr_t victim_pgn = find_victim_page();
addr_t swap_offset = allocate_swap_space();

krnl_pte_set_swap(krnl, pid, victim_pgn, 0, swap_offset);
krnl_stats_record_swap_out();

// Later: Swap in page
addr_t fpn = allocate_frame();
copy_from_swap(swap_offset, fpn);
krnl_pte_set_fpn(krnl, pid, victim_pgn, fpn);
krnl_stats_record_swap_in();
```

## Error Handling

### Check Return Values

```c
// Always check return values
if (krnl_alloc_for_process(krnl, pid, 0, rgid, size, &addr) != 0) {
    printf("[ERROR] Allocation failed for PID %u\n", pid);
    return -1;
}
```

### Validate Pointers

```c
// Check for NULL before dereferencing
struct pcb_t *proc = krnl_get_pcb_by_pid(krnl, pid);
if (proc == NULL) {
    printf("[ERROR] Invalid PID %u\n", pid);
    return -1;
}
```

### Use PID Validation

```c
// Validate PID before operations
if (!krnl_validate_pid(krnl, pid)) {
    printf("[ERROR] PID %u does not exist\n", pid);
    return -1;
}
```

## Best Practices

1. **Always use PID**: Never pass `struct pcb_t*` from user space to kernel
2. **Check NULL**: Validate all pointer returns before use
3. **Error handling**: Always check function return values
4. **Thread safety**: Kernel functions handle locking internally
5. **Statistics**: Record operations for performance analysis
6. **Debug info**: Use debug functions during development
7. **Resource cleanup**: Call `krnl_cleanup()` at shutdown

## Compilation Flags

### Enable 64-bit mode

```c
#define MM64
```

### Enable paging

```c
#define MM_PAGING
```

### Enable MLQ scheduling

```c
#define MLQ_SCHED
```

## Common Errors and Solutions

| Error | Cause | Solution |
|-------|-------|----------|
| "Invalid PID" | PID doesn't exist | Validate PID before use |
| Segmentation fault | NULL pointer dereference | Check return values |
| "Region not allocated" | Using freed memory | Validate region before access |
| Build error | Missing kernel headers | Check include paths in Makefile |

## Performance Tips

1. Cache frequently accessed structures (within same function scope)
2. Minimize kernel function calls in tight loops
3. Use bulk operations when possible
4. Profile using statistics functions

---

For more details, see `README.md` and `kernel/kernel.h`.
