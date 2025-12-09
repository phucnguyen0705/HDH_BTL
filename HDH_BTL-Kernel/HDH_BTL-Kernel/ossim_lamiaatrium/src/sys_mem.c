/*
 * Copyright (C) 2026 pdnguyen of HCMC University of Technology VNU-HCM
 */

/* LamiaAtrium release
 * Source Code License Grant: The authors hereby grant to Licensee
 * personal permission to use and modify the Licensed Source Code
 * for the sole purpose of studying while attending the course CO2018.
 */

#include "os-mm.h"
#include "syscall.h"
#include "libmem.h"
#include "queue.h"
#include "kernel.h"
#include <stdlib.h>

#ifdef MM64
#include "mm64.h"
#else
#include "mm.h"
#endif

//typedef char BYTE;

int __sys_memmap(struct krnl_t *krnl, uint32_t pid, struct sc_regs* regs)
{
   int memop = regs->a1;
   BYTE value;
   struct memphy_struct *mram;
   
   /*
    * @bksysnet: User/Kernel space separation implementation
    *            System call implementations are in kernel space.
    *            PCB access must be done via PID traversal through kernel structure.
    *            Direct PCB passing from userspace is prohibited.
    */

   /* Validate PID and get PCB through kernel mode traversal */
   struct pcb_t *caller = krnl_get_pcb_by_pid(krnl, pid);
   if (caller == NULL) {
       printf("[SYSCALL ERROR] Invalid PID %u in sys_memmap\n", pid);
       return -1;
   }
	
   switch (memop) {
   case SYSMEM_MAP_OP:
            /* Reserved process case - vmap page directory memset */
			vmap_pgd_memset(caller, regs->a2, regs->a3);
            break;
   case SYSMEM_INC_OP:
            /* Increase VMA limit */
            inc_vma_limit(caller, regs->a2, regs->a3);
            break;
   case SYSMEM_SWP_OP:
            /* Swap page operation */
            __mm_swap_page(caller, regs->a2, regs->a3);
            break;
   case SYSMEM_IO_READ:
            /* Read from physical memory - use kernel interface */
            mram = krnl_get_mram(krnl, pid);
            if (mram == NULL) {
                printf("[SYSCALL ERROR] Cannot get MRAM for PID %u\n", pid);
                return -1;
            }
            MEMPHY_read(mram, regs->a2, &value);
            regs->a3 = value;
            break;
   case SYSMEM_IO_WRITE:
            /* Write to physical memory - use kernel interface */
            mram = krnl_get_mram(krnl, pid);
            if (mram == NULL) {
                printf("[SYSCALL ERROR] Cannot get MRAM for PID %u\n", pid);
                return -1;
            }
            MEMPHY_write(mram, regs->a2, regs->a3);
            break;
   default:
            printf("[SYSCALL ERROR] Unknown memop code: %d\n", memop);
            break;
   }
   
   return 0;
}


