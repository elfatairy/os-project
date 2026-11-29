/*
 * fault_handler.c
 *
 *  Created on: Oct 12, 2022
 *      Author: HP
 */

#include "trap.h"
#include <kern/cpu/cpu.h>
#include <kern/cpu/sched.h>
#include <kern/disk/pagefile_manager.h>
#include <kern/mem/kheap.h>
#include <kern/mem/memory_manager.h>
#include <kern/proc/user_environment.h>

// 2014 Test Free(): Set it to bypass the PAGE FAULT on an instruction with this length and continue executing the next one
//  0 means don't bypass the PAGE FAULT
uint8 bypassInstrLength = 0;

uint32 *getPTEfromVA(uint32 *dir, uint32 va) {
  int x = PTX(va);
  uint32 *pt;
  int ret = get_page_table(dir, va, &pt);
  if (ret != TABLE_IN_MEMORY) {
    panic("something wrong in allocating page");
  }
  return &pt[x];
}

//===============================
// REPLACEMENT STRATEGIES
//===============================
// 2020
void setPageReplacmentAlgorithmLRU(int LRU_TYPE) {
  assert(LRU_TYPE == PG_REP_LRU_TIME_APPROX || LRU_TYPE == PG_REP_LRU_LISTS_APPROX);
  _PageRepAlgoType = LRU_TYPE;
}
void setPageReplacmentAlgorithmCLOCK() { _PageRepAlgoType = PG_REP_CLOCK; }
void setPageReplacmentAlgorithmFIFO() { _PageRepAlgoType = PG_REP_FIFO; }
void setPageReplacmentAlgorithmModifiedCLOCK() { _PageRepAlgoType = PG_REP_MODIFIEDCLOCK; }
/*2018*/ void setPageReplacmentAlgorithmDynamicLocal() { _PageRepAlgoType = PG_REP_DYNAMIC_LOCAL; }
/*2021*/ void setPageReplacmentAlgorithmNchanceCLOCK(int PageWSMaxSweeps) {
  _PageRepAlgoType = PG_REP_NchanceCLOCK;
  page_WS_max_sweeps = PageWSMaxSweeps;
}
/*2024*/ void setFASTNchanceCLOCK(bool fast) { FASTNchanceCLOCK = fast; };
/*2025*/ void setPageReplacmentAlgorithmOPTIMAL() { _PageRepAlgoType = PG_REP_OPTIMAL; };

// 2020
uint32 isPageReplacmentAlgorithmLRU(int LRU_TYPE) { return _PageRepAlgoType == LRU_TYPE ? 1 : 0; }
uint32 isPageReplacmentAlgorithmCLOCK() {
  if (_PageRepAlgoType == PG_REP_CLOCK)
    return 1;
  return 0;
}
uint32 isPageReplacmentAlgorithmFIFO() {
  if (_PageRepAlgoType == PG_REP_FIFO)
    return 1;
  return 0;
}
uint32 isPageReplacmentAlgorithmModifiedCLOCK() {
  if (_PageRepAlgoType == PG_REP_MODIFIEDCLOCK)
    return 1;
  return 0;
}
/*2018*/ uint32 isPageReplacmentAlgorithmDynamicLocal() {
  if (_PageRepAlgoType == PG_REP_DYNAMIC_LOCAL)
    return 1;
  return 0;
}
/*2021*/ uint32 isPageReplacmentAlgorithmNchanceCLOCK() {
  if (_PageRepAlgoType == PG_REP_NchanceCLOCK)
    return 1;
  return 0;
}
/*2021*/ uint32 isPageReplacmentAlgorithmOPTIMAL() {
  if (_PageRepAlgoType == PG_REP_OPTIMAL)
    return 1;
  return 0;
}

//===============================
// PAGE BUFFERING
//===============================
void enableModifiedBuffer(uint32 enableIt) { _EnableModifiedBuffer = enableIt; }
uint8 isModifiedBufferEnabled() { return _EnableModifiedBuffer; }

void enableBuffering(uint32 enableIt) { _EnableBuffering = enableIt; }
uint8 isBufferingEnabled() { return _EnableBuffering; }

void setModifiedBufferLength(uint32 length) { _ModifiedBufferLength = length; }
uint32 getModifiedBufferLength() { return _ModifiedBufferLength; }

//===============================
// FAULT HANDLERS
//===============================

//==================
// [0] INIT HANDLER:
//==================
void fault_handler_init() {
  // setPageReplacmentAlgorithmLRU(PG_REP_LRU_LISTS_APPROX);
  setPageReplacmentAlgorithmFIFO();
}
//==================
// [1] MAIN HANDLER:
//==================
/*2022*/
uint32 last_eip = 0;
uint32 before_last_eip = 0;
uint32 last_fault_va = 0;
uint32 before_last_fault_va = 0;
int8 num_repeated_fault = 0;
extern uint32 sys_calculate_free_frames();

struct Env *last_faulted_env = NULL;

void fault_handler(struct Trapframe *tf) {
  /******************************************************/
  // Read processor's CR2 register to find the faulting address
  uint32 fault_va = rcr2();
  // cprintf("************Faulted VA = %x************\n", fault_va);
  //	print_trapframe(tf);
  /******************************************************/

  // If same fault va for 3 times, then panic
  // UPDATE: 3 FAULTS MUST come from the same environment (or the kernel)
  struct Env *cur_env = get_cpu_proc();

  if (last_fault_va == fault_va && last_faulted_env == cur_env) {
    num_repeated_fault++;
    if (num_repeated_fault == 3) {
      print_trapframe(tf);
      panic("Failed to handle fault! fault @ at va = %x from eip = %x causes va (%x) to be faulted for 3 successive times\n", before_last_fault_va, before_last_eip, fault_va);
    }
  } else {
    before_last_fault_va = last_fault_va;
    before_last_eip = last_eip;
    num_repeated_fault = 0;
  }
  last_eip = (uint32)tf->tf_eip;
  last_fault_va = fault_va;
  last_faulted_env = cur_env;
  /******************************************************/

  // 2017: Check stack overflow for Kernel
  int userTrap = 0;
  if ((tf->tf_cs & 3) == 3) {
    userTrap = 1;
  }

  if (!userTrap) {
    struct CpuInfo *c = mycpu();
    // cprintf("trap from KERNEL\n");
    if (cur_env && fault_va >= (uint32)cur_env->kstack && fault_va < (uint32)cur_env->kstack + PAGE_SIZE)
      panic("User Kernel Stack: overflow exception!");
    else if (fault_va >= (uint32)c->stack && fault_va < (uint32)c->stack + PAGE_SIZE)
      panic("Sched Kernel Stack of CPU #%d: overflow exception!", c - cpus);
#if USE_KHEAP
    if (fault_va >= KERNEL_HEAP_MAX)
      panic("Kernel: heap overflow exception!");
#endif
  }
  // 2017: Check stack underflow for User
  else {
    // cprintf("trap from USER\n");
    if (fault_va >= USTACKTOP && fault_va < USER_TOP)
      panic("User: stack underflow exception!");
  }

  // get a pointer to the environment that caused the fault at runtime
  struct Env *faulted_env = cur_env;
  if (faulted_env == NULL) {
    cprintf("\nFaulted VA = %x\n", fault_va);
    print_trapframe(tf);
    panic("faulted env == NULL!");
  }
  // check the faulted address, is it a table or not ?
  // If the directory entry of the faulted address is NOT PRESENT then
  if ((faulted_env->env_page_directory[PDX(fault_va)] & PERM_PRESENT) != PERM_PRESENT) {
    // we have a table fault =============================================================
    //		cprintf("[%s] user TABLE fault va %08x\n", curenv->prog_name, fault_va);
    //		print_trapframe(tf);

    faulted_env->tableFaultsCounter++;

    // cprintf("table fault @va = %x, from env %s - %d\n", fault_va, faulted_env->prog_name, faulted_env->env_id);
    // print_trapframe(tf);

    table_fault_handler(faulted_env, fault_va);
  } else {

    if (userTrap) {
      /*============================================================================================*/
      // TODO: [PROJECT'26.GM#3] FAULT HANDLER I - [11] Check for invalid pointers
      //(e.g. pointing to unmarked user heap page, kernel or wrong access rights),
      // your code is here
      //			if(((void *)fault_va) == NULL){
      //				env_exit();
      //			}
      uint32 *ptr_dir = faulted_env->env_page_directory;
      uint32 *ptr_table;
      int ret = get_page_table(ptr_dir, fault_va, &ptr_table);
      if (ret != TABLE_IN_MEMORY) {
        cprintf("something wrong in allocating page");
        env_exit();
        return;
      }
      int table_index = PTX(fault_va);
      uint32 pte = ptr_table[table_index];
      if ((fault_va >= USER_HEAP_START) && (fault_va < USER_HEAP_MAX)) {
        if ((pte & PERM_UHPAGE) == 0) {
          cprintf("you can't point to unmarked page");
          env_exit();
          return;
        }
      }
      if (fault_va >= USER_LIMIT) {
        cprintf("you can't access kernal space");
        env_exit();
        return;
      }

      if (EXTRACT_ADDRESS(pte) != 0 && ((pte & PERM_WRITEABLE)) == 0) {
        cprintf("you can't write this page is read-only");
        cprintf("%x\n", pte & 0xFFF);
        env_exit();
        return;
      }

      /*============================================================================================*/
    }
    /*2022: Check if fault due to Access Rights */
    int perms = pt_get_page_permissions(faulted_env->env_page_directory, fault_va);
    if (perms & PERM_PRESENT)
      panic("Page @va=%x is exist! page fault due to violation of ACCESS RIGHTS\n", fault_va);
    /*============================================================================================*/

    // we have normal page fault =============================================================
    faulted_env->pageFaultsCounter++;

    //		cprintf("[%08s] user PAGE fault va %08x\n", faulted_env->prog_name, fault_va);
    //		cprintf("\nPage working set BEFORE fault handler...\n");
    //		env_page_ws_print(faulted_env);
    // int ffb = sys_calculate_free_frames();

    if (isBufferingEnabled()) {
      __page_fault_handler_with_buffering(faulted_env, fault_va);
    } else {
      page_fault_handler(faulted_env, fault_va);
    }

    // 2026: IF SUCCESSFULLY HANDLE THE FAULT, RESET THE REPETITION VALUE (Bug is handled el7 :))
    // To avoid considering 3 successive SUCCESSFUL faults on same page as an error
    {
      num_repeated_fault = 0;
      last_eip = 0;
      before_last_eip = 0;
      last_fault_va = 0;
      before_last_fault_va = 0;
    }
    //		cprintf("\nPage working set AFTER fault handler...\n");
    //		env_page_ws_print(faulted_env);
    //		int ffa = sys_calculate_free_frames();
    //		cprintf("fault handling @%x: difference in free frames (after - before = %d)\n", fault_va, ffa - ffb);
  }

  /*************************************************************/
  // Refresh the TLB cache
  tlbflush();
  /*************************************************************/
}

//=========================
// [2] TABLE FAULT HANDLER:
//=========================
void table_fault_handler(struct Env *curenv, uint32 fault_va) {
  // cprintf("table_fault_handler @%x\n", fault_va);
  // panic("table_fault_handler() is not implemented yet...!!");
  // Check if it's a stack page
  uint32 *ptr_table;
#if USE_KHEAP
  {
    ptr_table = create_page_table(curenv->env_page_directory, (uint32)fault_va);
  }
#else
  {
    __static_cpt(curenv->env_page_directory, (uint32)fault_va, &ptr_table);
  }
#endif
}

//=========================
// [3] PAGE FAULT HANDLER:
//=========================
/* Calculate the number of page faults according th the OPTIMAL replacement strategy
 * Given:
 * 	1. Initial Working Set List (that the process started with)
 * 	2. Max Working Set Size
 * 	3. Page References List (contains the stream of referenced VAs till the process finished)
 *
 * 	IMPORTANT: This function SHOULD NOT change any of the given lists
 */
int get_optimal_num_faults(struct WS_List *initWorkingSet, int maxWSSize, struct PageRef_List *pageReferences) {
  panic("get_optimal_num_faults() is not implemented yet...!!");
}

void page_fault_handler(struct Env *faulted_env, uint32 fault_va) {
#if USE_KHEAP
  struct WorkingSetElement *t2WSElement = NULL;
  uint32 activeWSSize = LIST_SIZE(&(faulted_env->page_WS_active_list));
  uint32 secondWSSize = LIST_SIZE(&(faulted_env->page_WS_second_list));
#else
  int iWS = faulted_env->page_last_WS_index;
  uint32 activeWSSize = env_page_ws_get_size(faulted_env);
#endif

  if (activeWSSize + secondWSSize < (faulted_env->page_WS_max_size)) {
    if (isPageReplacmentAlgorithmFIFO()) {
      // TODO: [PROJECT'26.GM#3] FAULT HANDLER I - [12] Placement
      // Your code is here
      // Comment the following line
      //			panic("page_fault_handler().FIFO PLACEMENT is not implemented yet...!!");
      struct FrameInfo *frame = NULL;
      int ret1 = allocate_frame(&frame);
      if (ret1 != 0) {
        panic("there is no free frames");
      }
      int t_p_index = PTX(fault_va);
      uint32 *ptr_page_table;
      int ret = get_page_table(faulted_env->env_page_directory, fault_va, &ptr_page_table);
      if (ret != TABLE_IN_MEMORY) {
        panic("something wrong in allocating page");
      }
      int PERM = (ptr_page_table[t_p_index] & 0xFFF) | PERM_USER | PERM_WRITEABLE;
      map_frame(faulted_env->env_page_directory, frame, fault_va, PERM);
      int ret2 = pf_read_env_page(faulted_env, (void *)fault_va);
      if (ret2 == E_PAGE_NOT_EXIST_IN_PF) {
        bool is_s = (fault_va >= USTACKBOTTOM && fault_va < USTACKTOP);
        bool is_h = (fault_va >= USER_HEAP_START && fault_va < USER_HEAP_MAX);

        if (is_s || is_h) {
          struct WorkingSetElement *n_element = env_page_ws_list_create_element(faulted_env, fault_va);
          if (faulted_env->page_last_WS_element == NULL) {
            LIST_INSERT_TAIL(&(faulted_env->page_WS_active_list), n_element);
          } else {
            LIST_INSERT_BEFORE(&(faulted_env->page_WS_active_list), faulted_env->page_last_WS_element, n_element);
          }

          if (LIST_SIZE(&(faulted_env->page_WS_active_list)) == faulted_env->page_WS_max_size &&
              faulted_env->page_last_WS_element == NULL) {
            faulted_env->page_last_WS_element = LIST_FIRST(&(faulted_env->page_WS_active_list));
          }
        } else {
          cprintf("the address is not exist in page file");
          env_exit();
        }

      } else {
        struct WorkingSetElement *n_element = env_page_ws_list_create_element(faulted_env, fault_va);
        if (faulted_env->page_last_WS_element == NULL) {
          LIST_INSERT_TAIL(&(faulted_env->page_WS_active_list), n_element);
        } else {
          LIST_INSERT_BEFORE(&(faulted_env->page_WS_active_list), faulted_env->page_last_WS_element, n_element);
        }

        if (LIST_SIZE(&(faulted_env->page_WS_active_list)) == faulted_env->page_WS_max_size &&
            faulted_env->page_last_WS_element == NULL) {
          faulted_env->page_last_WS_element = LIST_FIRST(&(faulted_env->page_WS_active_list));
        }
      }

    } else if (isPageReplacmentAlgorithmLRU(PG_REP_LRU_LISTS_APPROX)) {
      // TODO: [PROJECT'26.IM#1] FAULT HANDLER II - [2] LRU Placement
      // Your code is here
      // Comment the following line
      // panic("page_fault_handler().LRU PLACEMENT is not implemented yet...!!");
      // struct WorkingSetElement *ele;
      // LIST_FOREACH(ele, &(faulted_env->page_WS_active_list), WorkingSetElement) {
      // }
      // LIST_LAST(head)
      if (activeWSSize >= ((faulted_env->page_WS_max_size) - (faulted_env->page_2nd_WS_size))) {
        struct WorkingSetElement *tail_ele = LIST_LAST(&(faulted_env->page_WS_active_list));
        LIST_REMOVE(&(faulted_env->page_WS_active_list), tail_ele);
        LIST_INSERT_HEAD(&(faulted_env->page_WS_second_list), tail_ele);
        uint32 *pteT = getPTEfromVA(faulted_env->env_page_directory, tail_ele->virtual_address);
        *pteT = *pteT & ~PERM_PRESENT;
        tlb_invalidate(faulted_env->env_page_directory, (void *)ROUNDDOWN(tail_ele->virtual_address, PAGE_SIZE));
      }

      ////////////////////////////////////////////////////////////////////////
      struct WorkingSetElement *ele = LIST_FIRST(&(faulted_env->page_WS_second_list));
      uint32 count = 0;
      int found = 0;
      secondWSSize = LIST_SIZE(&(faulted_env->page_WS_second_list));
      while (ele != NULL && count < secondWSSize) {
        if (ROUNDDOWN(fault_va, PAGE_SIZE) != ROUNDDOWN(ele->virtual_address, PAGE_SIZE)) {
          ele = LIST_NEXT((ele));
        } else {
          found = 1;
          break;
        }
        count++;
      }
      if (found) {
        LIST_REMOVE(&(faulted_env->page_WS_second_list), ele);
        LIST_INSERT_HEAD(&(faulted_env->page_WS_active_list), ele);
      } else {
        struct FrameInfo *frame = NULL;
        if (allocate_frame(&frame) != 0) {
          panic("there is no free frames");
        }
        uint32 *fault_pte = getPTEfromVA(faulted_env->env_page_directory, fault_va);
        int perm = (*fault_pte & 0xFFF) | PERM_USER | PERM_WRITEABLE;

        map_frame(faulted_env->env_page_directory, frame, fault_va, perm);

        int ret2 = pf_read_env_page(faulted_env, (void *)fault_va);
        if (ret2 == E_PAGE_NOT_EXIST_IN_PF) {
          bool is_s = (fault_va >= USTACKBOTTOM && fault_va < USTACKTOP);
          bool is_h = (fault_va >= USER_HEAP_START && fault_va < USER_HEAP_MAX);

          if (is_s || is_h) {
            memset((void *)ROUNDDOWN(fault_va, PAGE_SIZE), 0, PAGE_SIZE);
          } else {
            unmap_frame(faulted_env->env_page_directory, fault_va);
            cprintf("the address is not exist in page file");
            env_exit();
          }
        }
        struct WorkingSetElement *n_ele = env_page_ws_list_create_element(faulted_env, fault_va);
        LIST_INSERT_HEAD(&(faulted_env->page_WS_active_list), n_ele);
      }

      uint32 *pteH = getPTEfromVA(faulted_env->env_page_directory, fault_va);
      *pteH = *pteH | PERM_PRESENT;
      tlb_invalidate(faulted_env->env_page_directory, (void *)ROUNDDOWN(fault_va, PAGE_SIZE));
    }
  } else {
    if (isPageReplacmentAlgorithmFIFO()) {
      // TODO: [PROJECT'26.IM#1] FAULT HANDLER II - [1] FIFO Replacement
      // Your code is here
      // Comment the following line
      // panic("page_fault_handler().FIFO REPLACEMENT is not implemented yet...!!");
      struct WorkingSetElement *f_ele = faulted_env->page_last_WS_element;
      struct WorkingSetElement *next_ele = LIST_NEXT(f_ele);
      int f_idx = PTX(f_ele->virtual_address);
      uint32 *f_t;
      int f_ret = get_page_table(faulted_env->env_page_directory, f_ele->virtual_address, &f_t);
      if (f_ret != TABLE_IN_MEMORY) {
        panic("something wrong in allocating page");
      }
      uint32 pte = f_t[f_idx];
      uint32 restorePerm = pte & 0xFFF & ~(PERM_PRESENT | PERM_USED | PERM_MODIFIED); //
      if ((pte & PERM_MODIFIED) != 0) {                                               //
        struct FrameInfo *frame = get_frame_info(faulted_env->env_page_directory, f_ele->virtual_address, &f_t);
        pf_update_env_page(faulted_env, f_ele->virtual_address, frame);
      }
      unmap_frame(faulted_env->env_page_directory, f_ele->virtual_address);
      pt_set_page_permissions(faulted_env->env_page_directory, f_ele->virtual_address, restorePerm, 0); //
      ///////////////////////////////////////////////////////////////////////
      struct FrameInfo *frame = NULL;
      int ret1 = allocate_frame(&frame);
      if (ret1 != 0) {
        panic("there is no free frames");
      }
      int t_p_index = PTX(fault_va);
      uint32 *ptr_page_table;
      int ret = get_page_table(faulted_env->env_page_directory, fault_va, &ptr_page_table);
      if (ret != TABLE_IN_MEMORY) {
        panic("something wrong in allocating page");
      }
      int PERM = (ptr_page_table[t_p_index] & 0xFFF) | PERM_USER | PERM_WRITEABLE;
      map_frame(faulted_env->env_page_directory, frame, fault_va, PERM);
      int ret2 = pf_read_env_page(faulted_env, (void *)fault_va);
      if (ret2 == E_PAGE_NOT_EXIST_IN_PF) {
        bool is_s = (fault_va >= USTACKBOTTOM && fault_va < USTACKTOP);
        bool is_h = (fault_va >= USER_HEAP_START && fault_va < USER_HEAP_MAX);
        if (is_s || is_h) {
          f_ele->virtual_address = fault_va;
        } else {
          cprintf("the address is not exist in page file");
          env_exit();
        }
      }
      // struct WorkingSetElement *n_ele = faulted_env->page_last_WS_element;
      f_ele->virtual_address = fault_va;
      if (next_ele == NULL) {
        next_ele = LIST_FIRST(&(faulted_env->page_WS_active_list));
      }
      faulted_env->page_last_WS_element = next_ele;

    } else if (isPageReplacmentAlgorithmLRU(PG_REP_LRU_LISTS_APPROX)) {
      // TODO: [PROJECT'26.IM#1] FAULT HANDLER II - [3] LRU Replacement
      // Your code is here
      // Comment the following line
      // panic("page_fault_handler().LRU REPLACEMENT is not implemented yet...!!");
      struct WorkingSetElement *ele = LIST_FIRST(&(faulted_env->page_WS_second_list));
      uint32 count = 0;
      int found = 0;
      while (ele != NULL && count < secondWSSize) {
        if (ROUNDDOWN(fault_va, PAGE_SIZE) != ROUNDDOWN(ele->virtual_address, PAGE_SIZE)) {
          ele = LIST_NEXT((ele));
        } else {
          found = 1;
          break;
        }
        count++;
      }
      struct WorkingSetElement *tail_ele = LIST_LAST(&(faulted_env->page_WS_active_list));
      if (found) {
        LIST_REMOVE(&(faulted_env->page_WS_active_list), tail_ele);
        //////
        LIST_REMOVE(&(faulted_env->page_WS_second_list), ele);
        LIST_INSERT_HEAD(&(faulted_env->page_WS_active_list), ele);
        //////
        LIST_INSERT_HEAD(&(faulted_env->page_WS_second_list), tail_ele);
        uint32 *pteT = getPTEfromVA(faulted_env->env_page_directory, tail_ele->virtual_address);
        *pteT = *pteT & ~PERM_PRESENT;
        tlb_invalidate(faulted_env->env_page_directory, (void *)ROUNDDOWN(tail_ele->virtual_address, PAGE_SIZE));
        uint32 *pteH = getPTEfromVA(faulted_env->env_page_directory, ele->virtual_address);
        *pteH = *pteH | PERM_PRESENT;
        tlb_invalidate(faulted_env->env_page_directory, (void *)ROUNDDOWN(ele->virtual_address, PAGE_SIZE));
      } else {
        struct WorkingSetElement *tail2_ele = LIST_LAST(&(faulted_env->page_WS_second_list));
        uint32 *t2_pte = getPTEfromVA(faulted_env->env_page_directory, tail2_ele->virtual_address);
        uint32 *t2_page_table;
        struct FrameInfo *t2_frame = get_frame_info(faulted_env->env_page_directory, tail2_ele->virtual_address, &t2_page_table);
        if ((*t2_pte & PERM_MODIFIED) != 0 && t2_frame != NULL) {
          pf_update_env_page(faulted_env, tail2_ele->virtual_address, t2_frame);
        }
        unmap_frame(faulted_env->env_page_directory, tail2_ele->virtual_address);

        struct FrameInfo *frame = NULL;
        if (allocate_frame(&frame) != 0) {
          panic("there is no free frames");
        }
        uint32 *pte = getPTEfromVA(faulted_env->env_page_directory, fault_va);
        int perm = (*pte & 0xFFF) | PERM_USER | PERM_WRITEABLE;;
        map_frame(faulted_env->env_page_directory, frame, fault_va, perm);

        int ret2 = pf_read_env_page(faulted_env, (void *)fault_va);
        if (ret2 == E_PAGE_NOT_EXIST_IN_PF) {
          bool is_s = (fault_va >= USTACKBOTTOM && fault_va < USTACKTOP);
          bool is_h = (fault_va >= USER_HEAP_START && fault_va < USER_HEAP_MAX);

          if (is_s || is_h) {
            memset((void *)ROUNDDOWN(fault_va, PAGE_SIZE), 0, PAGE_SIZE);
          } else {
            unmap_frame(faulted_env->env_page_directory, fault_va);
            cprintf("the address is not exist in page file");
            env_exit();
          }
        }
        struct WorkingSetElement *n_ele = env_page_ws_list_create_element(faulted_env, fault_va);
        LIST_REMOVE(&(faulted_env->page_WS_active_list), tail_ele);
        LIST_INSERT_HEAD(&(faulted_env->page_WS_active_list), n_ele);
        uint32 *pteH = getPTEfromVA(faulted_env->env_page_directory, n_ele->virtual_address);
        *pteH = *pteH | PERM_PRESENT;
        tlb_invalidate(faulted_env->env_page_directory, (void *)ROUNDDOWN(tail_ele->virtual_address, PAGE_SIZE));
        // if (tail2_ele != NULL) {
        LIST_REMOVE(&(faulted_env->page_WS_second_list), tail2_ele);
        kfree(tail2_ele);
        LIST_INSERT_HEAD(&(faulted_env->page_WS_second_list), tail_ele);
        uint32 *pteT = getPTEfromVA(faulted_env->env_page_directory, tail_ele->virtual_address);
        *pteT = *pteT & ~PERM_PRESENT;
        tlb_invalidate(faulted_env->env_page_directory, (void *)ROUNDDOWN(tail_ele->virtual_address, PAGE_SIZE));
        // } else {
        //   kfree(tail_ele);
        // }
      }
    }
  }
}

void __page_fault_handler_with_buffering(struct Env *curenv, uint32 fault_va) {
  panic("this function is not required...!!");
}
