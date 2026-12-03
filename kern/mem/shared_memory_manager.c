#include "shared_memory_manager.h"
#include <inc/memlayout.h>

#include "kheap.h"
#include "memory_manager.h"
#include <inc/assert.h>
#include <inc/environment_definitions.h>
#include <inc/error.h>
#include <inc/mmu.h>
#include <inc/queue.h>
#include <inc/string.h>
#include <inc/syscall.h>
#include <kern/cpu/cpu.h>
#include <kern/proc/user_environment.h>

void free_share(struct Share *ptrShare);
struct Share *alloc_share(int32 ownerID, char *shareName, uint32 size, uint8 isWritable);

/************************************************************************************/
//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//
// TODO: [PROJECT'26.IM#6] SHARED MEMORY - [0] GIVEN FUNCTIONS
//===========================
// [1] INITIALIZE SHARES:
//===========================
// Initialize the list and the corresponding lock
void sharing_init() {
#if USE_KHEAP
  LIST_INIT(&AllShares.shares_list);
  init_kspinlock(&AllShares.shareslock, "shares lock");
  // init_sleeplock(&AllShares.sharessleeplock, "shares sleep lock");
#else
  panic("not handled when KERN HEAP is disabled");
#endif
}
//===========================
// [2] Allocate ShareHandle:
//===========================
// Allocate ShareHandle object from the local storage of the given env
// Return:
//	a) if found: new ShareHandle object
//	b) else: NULL
struct ShareHandle *allocate_share_handle(struct Env *e) {
  struct ShareHandle *handle = LIST_FIRST(&(e->__fshl__));
  if (handle == NULL)
    return NULL;
  LIST_REMOVE(&(e->__fshl__), handle);
  return handle;
}
//===========================
// [3] Free ShareHandle:
//===========================
// Free ShareHandle object by adding it to the local storage of the given env
void free_share_handle(struct Env *e, struct ShareHandle *shareHandle) {
  if (shareHandle == NULL)
    return;
  memset(shareHandle, 0, sizeof(struct ShareHandle));
  LIST_INSERT_HEAD(&(e->__fshl__), shareHandle);
}
//=========================
// [4] Find Share Object:
//=========================
// Search for the given shared object in the "shareHandles" of the owner env
// Return:
//	a) if found: ID of the shared object
//	b) else: E_SHARED_MEM_NOT_EXISTS
int find_share(int32 ownerID, char *name) {
#if USE_KHEAP
  struct Env *ownerEnv;
  envid2env(ownerID, &ownerEnv, 0);

  int ret = E_SHARED_MEM_NOT_EXISTS;
  struct ShareHandle *shrHandle = NULL;
  acquire_kspinlock(&(ownerEnv->shareHandles.handleslock));
  {
    LIST_FOREACH(shrHandle, &(ownerEnv->shareHandles.share_handles_list), ShareHandle) {
      // cprintf("shared var name = %s compared with %s\n", name, shr->name);
      if (strcmp(name, shrHandle->name) == 0) {
        // cprintf("%s found\n", name);
        ret = shrHandle->ID;
        break;
      }
    }
  }
  release_kspinlock(&(ownerEnv->shareHandles.handleslock));
  return ret;
#else
  panic("not handled when KERN HEAP is disabled");
#endif
}
/************************************************************************************/

//==================================================================================//
//============================ REQUIRED FUNCTIONS ==================================//
//==================================================================================//

//=====================================
// [1] Alloc & Initialize Share Object:
//=====================================
// Allocates a new shared object and initialize its member
// It dynamically creates the "framesStorage"
// Return: allocatedObject (pointer to struct Share) passed by reference
struct Share *alloc_share(int32 ownerID, char *shareName, uint32 size, uint8 isWritable) {
  // TODO: [PROJECT'26.IM#6] SHARED MEMORY - [1] alloc_share
  // Your code is here
  // Comment the following line
  //  panic("alloc_share() is not implemented yet...!!");
  struct Share *share = kmalloc(sizeof(struct Share));
  if (share == NULL) {
    return NULL;
  }
  share->ID = ((uint32)share) & 0x7fffffff;
  share->references = 1;
  share->isWritable = isWritable;
  share->ownerID = ownerID;
  share->size = size;
  share->handle = NULL;
  strncpy(share->name, shareName, NAMELEN - 1);
	share->name[NAMELEN - 1] = '\0';
  uint32 nPages = ROUNDUP(size, PAGE_SIZE) / PAGE_SIZE;

  uint32 frameStorageSize = sizeof(struct FrameInfo *) * nPages;
  share->framesStorage = kmalloc(frameStorageSize);
  if (share->framesStorage == NULL) {
    kfree(share);
    return NULL;
  }
  memset(share->framesStorage, 0, frameStorageSize);

  return share;
}

//=========================
// [2] Create Share Object:
//=========================
int create_shared_object(int32 ownerID, char *shareName, uint32 size, uint8 isWritable, void *virtual_address) {
  // TODO: [PROJECT'26.IM#6] SHARED MEMORY - [4] create_shared_object
  // Your code is here
  // Comment the following line
  //  panic("create_shared_object() is not implemented yet...!!");

  struct Env *myenv = get_cpu_proc(); // The calling environment

  int s = 0;
  if (get_share_info(ownerID, shareName, &s) != E_SHARED_MEM_NOT_EXISTS) {
    return E_SHARED_MEM_EXISTS;
  }

  struct ShareHandle *shareHandle = NULL;
  acquire_kspinlock(&myenv->shareHandles.handleslock);
  {
    shareHandle = allocate_share_handle(myenv);
  }
  release_kspinlock(&myenv->shareHandles.handleslock);
  if (shareHandle == NULL) {
    return E_NO_SHARE_HANDLE;
  }

  struct Share *share = alloc_share(ownerID, shareName, size, isWritable);
  if (share == NULL) {
    acquire_kspinlock(&myenv->shareHandles.handleslock);
    {
      free_share_handle(myenv, shareHandle);
    }
    release_kspinlock(&myenv->shareHandles.handleslock);
    return E_NO_SHARE;
  }

  shareHandle->ID = share->ID;
  strncpy(shareHandle->name, shareName, NAMELEN - 1);
  shareHandle->name[NAMELEN - 1] = '\0';
  share->handle = shareHandle;

  uint32 va = (uint32)virtual_address;
  uint32 limit = va + size;
  struct FrameInfo *frame = NULL;
  int i = 0;

  while (va < limit) {
    if (allocate_frame(&frame) != 0) {
      panic("There is no free memory");
    }

    map_frame(myenv->env_page_directory, frame, va, PERM_USER | PERM_UHPAGE | PERM_WRITEABLE);
    share->framesStorage[i] = frame;

    va += PAGE_SIZE;
    i++;
  }

  acquire_kspinlock(&AllShares.shareslock);
  {
    LIST_INSERT_TAIL(&AllShares.shares_list, share);
  }
  release_kspinlock(&AllShares.shareslock);

  acquire_kspinlock(&myenv->shareHandles.handleslock);
  {
    LIST_INSERT_TAIL(&myenv->shareHandles.share_handles_list, shareHandle);
  }
  release_kspinlock(&myenv->shareHandles.handleslock);

  return share->ID;
}

//==============================
// [3] Get Info of Share Object:
//==============================
int get_share_info(int32 ownerID, char *shareName, int *size) {
  // TODO: [PROJECT'26.IM#6] SHARED MEMORY - [2] get_share_info
  // Your code is here
  // Comment the following line
  // panic("get_share_info() is not implemented yet...!!");
  if (size != NULL) {
    *size = 0;
  }

  struct Env *e = NULL;
  if (envid2env(ownerID, &e, 0) != 0) {
    return E_SHARED_MEM_NOT_EXISTS;
  }

  int ret = E_SHARED_MEM_NOT_EXISTS;
  struct ShareHandle *sh = NULL;
  acquire_kspinlock(&e->shareHandles.handleslock);
  {
    LIST_FOREACH(sh, &e->shareHandles.share_handles_list, ShareHandle) {
      if (strcmp(sh->name, shareName) == 0) {
        struct Share *share = (struct Share *)(sh->ID | 0x80000000);
        if (share->ID == sh->ID) {
          if (size != NULL) {
            *size = share->size;
          }
          ret = sh->ID;
          break;
        }
      }
    }
  }
  release_kspinlock(&e->shareHandles.handleslock);

  return ret;
}

//======================
// [4] Get Share Object:
//======================
int get_shared_object(int shareID, void *virtual_address) {
  // TODO: [PROJECT'26.IM#6] SHARED MEMORY - [6] get_shared_object
  // Your code is here
  // Comment the following line
  // panic("get_shared_object() is not implemented yet...!!");

  struct Env *myenv = get_cpu_proc(); // The calling environment

  struct Share *share = NULL;
  struct Share *iter = NULL;
  acquire_kspinlock(&AllShares.shareslock);
  {
    LIST_FOREACH(iter, &AllShares.shares_list, Share) {
      if (iter->ID == shareID) {
        share = iter;
        share->references++;
        break;
      }
    }
  }
  release_kspinlock(&AllShares.shareslock);

  if (share == NULL) {
    return E_SHARED_MEM_NOT_EXISTS;
  }

  uint32 va = (uint32)virtual_address;
  uint32 limit = va + share->size;
  int i = 0;

  while (va < limit) {
    int perms = PERM_USER | PERM_UHPAGE;
    if (share->isWritable) {
      perms |= PERM_WRITEABLE;
    }
    map_frame(myenv->env_page_directory, share->framesStorage[i], va, perms);

    va += PAGE_SIZE;
    i++;
  }

  return 0;
}

//==================================================================================//
//============================== BONUS FUNCTIONS ===================================//
//==================================================================================//
//=========================
// [1] Delete Share Object:
//=========================
// delete the given shared object from the "shares_list"
// it should free its framesStorage and the share object itself
void free_share(struct Share *ptrShare) {
  // TODO: [PROJECT'26.BONUS#4] EXIT #2 - [4] free_share
  // Your code is here
  // Comment the following line
  panic("free_share() is not implemented yet...!!");
}

//=========================
// [2] Free Share Object:
//=========================
int delete_shared_object(struct Env *e, int shareID, void *startVA) {
  // TODO: [PROJECT'26.BONUS#4] EXIT #2 - [5] delete_shared_object
  // Your code is here
  // Comment the following line
  panic("delete_shared_object() is not implemented yet...!!");
}
