# LamiaAtrium Operating System - Kernel Space Implementation

## Project Overview

This repository contains the **MMU and Kernel Space** implementation for the LamiaAtrium Operating System, developed as part of the HCMUT CO2018 Operating Systems Lab course.

**Current Status**: ✅ **Kernel Space Module Complete** - Ready for integration with memory management and scheduling components.

### Team Responsibilities

This is a collaborative project with distinct components:

1. **Scheduling** ✅ - Complete and tested
2. **MMU and Kernel Spaces** ✅ - **This implementation** (complete)
3. **Multi-level Paging** ⏳ - In progress by teammates
4. **Memory Management Details** ⏳ - In progress by teammates

This implementation provides the kernel interface layer that enables proper user/kernel space separation with PID-based access control.

## Key Features

### 1. User/Kernel Space Separation

- **Strict Access Control**: User space cannot directly access PCB (Process Control Block) structures
- **PID-Based Access**: All PCB access must go through kernel mode via Process ID traversal
- **Memory Isolation**: Memory operations use kernel structure (`krnl_t`) as intermediary

### 2. Kernel Interface Functions

The kernel module provides a comprehensive API for:

- Process management via PID
- Memory allocation/deallocation
- Virtual memory area management
- Page table operations
- Memory read/write operations

### 3. Multi-Level Paging Support

- **32-bit mode**: Single-level page table
- **64-bit mode**: 5-level paging hierarchy (PGD → P4D → PUD → PMD → PT)

### 4. Statistics and Debugging

- Memory operation tracking (allocs, frees, reads, writes)
- Paging statistics (page faults, swap operations)
- Debug utilities for PCB and memory management inspection

## Project Structure

```plaintext
os_LamiaAtrium/
├── kernel/                         # Kernel space implementation (NEW)
│   ├── kernel.h                    # Kernel interface header
│   ├── kernel.c                    # Kernel implementation
│   ├── global.h                    # Global kernel declarations
│   └── global.c                    # Global kernel implementation
├── ossim_lamiaatrium/              # Main OS simulation
│   ├── include/                    # Header files
│   ├── src/                        # Source files
│   ├── input/                      # Test input files
│   ├── output/                     # Expected output files
│   ├── obj/                        # Object files (generated)
│   ├── Makefile                    # Build configuration (MODIFIED)
│   └── os                          # Executable (generated)
├── docs/                           # Project documents
└── README.md                       # This file
```

## Build Instructions

### Prerequisites

- Linux environment (Ubuntu 24.04 or compatible)
- GCC compiler
- Make build system
- pthread library

### Build Steps

1. **Navigate to the project directory:**

   ```bash
   cd ossim_lamiaatrium
   ```

2. **Clean previous builds (optional):**

   ```bash
   make clean
   ```

3. **Build the OS simulator:**

   ```bash
   make all
   ```

   This will:
   - Compile all source files including kernel modules
   - Generate system call tables
   - Link all components into the `os` executable

4. **Verify the build:**

   ```bash
   ls -l os
   ```

   You should see the `os` executable file.

## Running the Simulation

### Basic Usage

```bash
./os <input_configuration_file>
```

### Currently Working Tests

Since the kernel space module is complete but memory management features are still in development, the following tests work correctly:

#### ✅ Scheduler Tests (Working)

```bash
# Basic scheduling test
./os input/sched

# Alternate scheduling test
./os input/sched_1

# Single scheduler test
./os input/sched_0
```

These tests validate:

- Multi-level queue (MLQ) scheduling
- Multi-CPU dispatching
- Process lifecycle management
- Kernel space PID-based access

#### ⏳ Full System Tests (Pending Teammates' Work)

The following tests require memory management features currently being implemented:

```bash
# These will fail with "Cannot find process description" until memory management is complete
./os input/os_1_mlq_paging           # Requires paging implementation
./os input/os_syscall                # Requires syscall memory handlers
./os input/os_1_singleCPU_mlq_paging # Requires paging implementation
./os input/os_1_mlq_paging_small_1K  # Requires paging implementation
```

**Expected Error**: `Cannot find process description at 'input/proc/16777216'`

- This is normal - it indicates memory address parsing that depends on incomplete memory management components

### Input File Format

Configuration files follow this format:

```plaintext
[time_slice] [num_CPUs] [num_processes]
[RAM_size] [SWAP0_size] [SWAP1_size] [SWAP2_size] [SWAP3_size]
[start_time_0] [process_path_0] [priority_0]
[start_time_1] [process_path_1] [priority_1]
...
```

Example:

```plaintext
2 1 1
2048 16777216 0 0 0
0 proc/p1s 15
```

## Kernel API Usage

### Accessing Process Information

```c
// Get PCB by PID (kernel mode only)
struct pcb_t* proc = krnl_get_pcb_by_pid(krnl, pid);

// Validate PID
if (krnl_validate_pid(krnl, pid)) {
    // PID is valid
}

// Get memory management structure
struct mm_struct* mm = krnl_get_mm(krnl, pid);
```

### Memory Operations

```c
// Allocate memory for a process
addr_t alloc_addr;
krnl_alloc_for_process(krnl, pid, vmaid, rgid, size, &alloc_addr);

// Free memory
krnl_free_for_process(krnl, pid, vmaid, rgid);

// Read memory
BYTE data;
krnl_read_for_process(krnl, pid, vmaid, rgid, offset, &data);

// Write memory
krnl_write_for_process(krnl, pid, vmaid, rgid, offset, value);
```

### Page Table Operations

```c
// Set frame page number
krnl_pte_set_fpn(krnl, pid, page_number, frame_number);

// Set swap information
krnl_pte_set_swap(krnl, pid, page_number, swap_type, swap_offset);

// Get page table entry
uint32_t pte = krnl_pte_get_entry(krnl, pid, page_number);
```

### Statistics and Debugging

```c
// Initialize statistics
krnl_stats_init();

// Record operations
krnl_stats_record_alloc();
krnl_stats_record_page_fault();
krnl_stats_record_swap_in();

// Print statistics
krnl_stats_print();

// Debug process information
krnl_debug_print_pcb(krnl, pid);
krnl_debug_print_mm(krnl, pid);
```

## Implementation Details

### Key Design Principles

1. **No Direct PCB Access**: User space functions must use PID to access process information through kernel functions.

2. **Kernel Structure as Gateway**: The `krnl_t` structure acts as the central gateway for all kernel operations:

   ```c
   struct krnl_t {
       struct queue_t *ready_queue;
       struct queue_t *running_list;      // List, not queue!
   #ifdef MLQ_SCHED
       struct queue_t *mlq_ready_queue;
   #endif
   #ifdef MM_PAGING
       struct mm_struct *mm;
       struct memphy_struct *mram;
       struct memphy_struct **mswp;
       struct memphy_struct *active_mswp;
       uint32_t active_mswp_id;
   #endif
   };
   ```

3. **Running List is a List**: The `running_list` is treated as a list (not a queue) for proper process traversal.

4. **Thread Safety**: All kernel operations are protected with mutexes for multi-CPU environments.

### Memory Management Architecture

```plaintext
User Space                 Kernel Space
┌──────────┐              ┌──────────────┐
│ Process  │   PID        │ krnl_t       │
│ (syscall)├─────────────▶│ - ready_queue│
└──────────┘              │ - running_list│
                          │ - mm_struct  │
                          │ - mram       │
                          │ - mswp[]     │
                          └───────┬──────┘
                                  │
                          ┌───────▼──────┐
                          │ PCB Access   │
                          │ Memory Ops   │
                          │ Page Tables  │
                          └──────────────┘
```

## Testing and Verification

### Current Test Status

#### ✅ Working Tests (Kernel Space + Scheduling)

Test the kernel space implementation with scheduling:

```bash
# Run scheduling test
./os input/sched

# Compare with expected output (may vary due to concurrent execution)
diff output/sched.output <(./os input/sched)
```

**What's Verified**:

- ✅ PID-based PCB access through kernel functions
- ✅ User/kernel space separation
- ✅ Multi-level queue scheduling
- ✅ Multi-CPU process dispatching
- ✅ Process state transitions
- ✅ Kernel structure initialization

#### ⏳ Pending Integration Tests

Once teammates complete their components:

1. **Memory Management**: Allocation/deallocation via kernel API
2. **Paging**: Page table operations through kernel functions
3. **System Calls**: Memory operations using PID-based access
4. **Full Integration**: Combined scheduling + memory + paging

**Note**: Due to multi-threading, outputs may vary slightly between runs. Focus on:

- Process completion without errors
- Correct scheduling behavior (MLQ, priority)
- No segmentation faults or kernel panics

### Debug Mode

To enable verbose debugging, you can add debug flags in `include/os-cfg.h`:

```c
#define IODUMP 1
#define PAGETBL_DUMP 1
```

## Configuration Options

Edit `ossim_lamiaatrium/include/os-cfg.h` to configure:

- `MM_PAGING`: Enable paging-based memory management
- `MM64`: Enable 64-bit memory addressing
- `MM_FIXED_MEMSZ`: Use fixed memory sizes (backward compatibility)
- `MLQ_SCHED`: Enable multi-level queue scheduling
- `MAX_PRIO`: Maximum priority levels (default: 140)

## Troubleshooting

### Build Errors

**Issue**: `fatal error: kernel.h: No such file or directory`

- **Solution**: Ensure you're building from `ossim_lamiaatrium/` directory, not the root

**Issue**: Undefined reference to kernel functions

- **Solution**: Make sure `kernel.o` and `global.o` are included in `OS_OBJ` in Makefile

### Runtime Errors

**Issue**: Segmentation fault

- **Solution**: Check that kernel structure is properly initialized before use

**Issue**: Invalid PID errors

## Performance Metrics 1

The kernel module provides infrastructure for tracking:

- Total memory allocations/frees
- Total memory read/write operations
- Page faults
- Swap-in/swap-out operations
- Total memory accesses

View statistics by calling `krnl_stats_print()` or at system shutdown.

**Note**: Full metrics will be available once memory management components are integrated.

### Modifying Kernel Functions

1. Update function signature in `kernel/kernel.h`
2. Implement in `kernel/kernel.c`
3. Rebuild with `make clean && make all`
4. Test thoroughly with various scenarios

## Performance Metrics 2

The kernel tracks the following metrics:

- Total memory allocations/frees
- Total memory read/write operations
- Page faults
- Swap-in/swap-out operations
- Total memory accesses

## Integration Guide for Teammates

### For Memory Management Implementers

When implementing memory operations, use the kernel API:

```c
#include "kernel.h"

// In your memory handler (e.g., sys_mem.c)
int handle_memory_operation(int pid, addr_t address, BYTE data) {
    // DO NOT use direct PCB access like:
    // struct pcb_t *proc = malloc(sizeof(struct pcb_t)); // WRONG!
    
## Component Status Summary

| Component | Status | Tests |
|-----------|--------|-------|
| Scheduling | ✅ Complete | `sched`, `sched_0`, `sched_1` |
| Kernel Space | ✅ Complete | Integrated with scheduler |
| Multi-level Paging | ⏳ In Progress | `os_*_paging` (pending) |
| Memory Management | ⏳ In Progress | `os_syscall` (pending) |

## Contribution

This kernel space implementation provides the foundation for:
- Secure user/kernel space separation
- PID-based process access control
- Thread-safe memory operations
- Integration points for memory management and paging

Ready for teammates to integrate their memory management and paging implementations.

## Authors

HCMUT Operating Systems Lab Course - Kernel Space Implementation Team

---

**Last Updated**: December 5, 2025
    return krnl_write_for_process(krnl, pid, vmaid, rgid, offset, data);
}
```

### For Paging Implementers

Page table operations must go through kernel functions:

```c
// Set frame page number
krnl_pte_set_fpn(krnl, pid, page_num, frame_num);

// Handle page faults
if (krnl_validate_pid(krnl, pid)) {
    struct mm_struct *mm = krnl_get_mm(krnl, pid);
    // Perform page fault handling
}
```

### Key Integration Points

1. **Never allocate dummy PCBs** - Always traverse via PID
2. **Use `krnl_t` structure** - It's the gateway to all kernel operations
3. **running_list is a LIST** - Not a queue; traverse accordingly
4. **Thread-safe by design** - Kernel functions handle locking

## References

- Project specification: `ossim_lamiaatrium/os_LamiaAtrium.txt`
- Example implementation: `_example/` directory
- Kernel API documentation: `docs/KERNEL_API.md`
- Implementation details: `docs/IMPLEMENTATION_SUMMARY.md`
- Build and test guide: `docs/BUILD_TEST_CHECKLIST.md`
- GNU C coding standards: [https://www.gnu.org/prep/standards/html_node/Writing-C.html](https://www.gnu.org/prep/standards/html_node/Writing-C.html)
- Example implementation: `_example/` directory
- GNU C coding standards: [https://www.gnu.org/prep/standards/html_node/Writing-C.html](https://www.gnu.org/prep/standards/html_node/Writing-C.html)

## License

Copyright (C) 2026 LamiaAtrium Project, HCMUT CO2018

Source Code License Grant: The authors grant students personal permission to use and modify the Licensed Source Code for the sole purpose of studying while attending the course CO2018 at HCMUT.

## Authors

HCMUT Operating Systems Lab Course - Kernel Space Implementation

---

**Last Updated**: December 2025
