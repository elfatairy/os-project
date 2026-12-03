/*
 * ipc.c
 *
 *  Created on: Sep 28, 2026
 *      Author: HP
 */
#include <inc/error.h>
#include <inc/queue.h>
#include <inc/types.h>
// #include <kern/conc/channel.c>
#include <kern/ipc/ipc.h>
#include <kern/mem/kheap.h>
#include <kern/conc/channel.h>


//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//
/******************************************************************************/
// TODO: [PROJECT'26.IM#5] IPC#2 - [0] GIVEN FUNCTIONS
//=============================
//  [1] Allocate MailboxHandle:
//=============================
// Allocate MailboxHandle object from the local storage of the given env
// Return:
//	a) if found: new MailboxHandle object
//	b) else: NULL
struct MailboxHandle *allocate_mailbox_handle(struct Env *e) {
  struct MailboxHandle *handle = LIST_FIRST(&(e->__fmbhl__));
  if (handle == NULL)
    return NULL;
  LIST_REMOVE(&(e->__fmbhl__), handle);
  return handle;
}
//===========================
// [2] Free MailboxHandle:
//===========================
// Free MailboxHandle object by adding it to the local storage of the given env
void free_mailbox_handle(struct Env *e, struct MailboxHandle *mailboxHandle) {
  if (mailboxHandle == NULL)
    return;
  memset(mailboxHandle, 0, sizeof(struct MailboxHandle));
  LIST_INSERT_HEAD(&(e->__fmbhl__), mailboxHandle);
}
/******************************************************************************/

//=====================================================================================//
//============================== REQUIRED FUNCTIONS ===================================//
//=====================================================================================//

/**********************/
/*Kernel IPC Functions*/
/**********************/
int ipc_create_env_mailbox(struct Env *mozaa, uint32 mailboxsizememzuz) {
  // TODO: [PROJECT'26.IM#4] IPC#1 - [2] ipc_create_env_mailbox
  // Your code is here

  struct Mailbox *mozz = kmalloc(sizeof(struct Mailbox));
  if (mozz == NULL) {
    return E_NO_MEM;
  } else {
    mozaa->myMailBox = mozz;
    init_kspinlock(&mozz->lk, "my mail box lock zzuzzzzzz");
    acquire_kspinlock(&mozz->lk);
    mozz->ownerID = mozaa->env_id;
    mozz->msgsCnt = 0;
    mozz->msgsMaxCnt = mailboxsizememzuz;
    mozz->name[0] = '\0';
    for (int i = 0; i < MB_MAX_SENDERS; i++) {
      mozz->senders[i] = 0;
    }
    for (int i = 0; i < MB_MAX_RECEIVERS; i++) {
      mozz->receivers[i] = 0;
    }
    mozz->messages.lh_first = NULL;
    init_channel(&(mozz->blockedSenders),"shared mail");
    init_channel(&(mozz->blockedReceivers),"shared mail");
    release_kspinlock(&mozz->lk);
  }

  // Comment the following line
  //	warn("Not Implemented Yet!");

  // Note: this function already called in initialize_environment(...)
  return 0;
}
int ipc_delete_env_mailbox(struct Env *mozz) {
  // TODO: [PROJECT'26.IM#4] IPC#1 - [3] ipc_delete_env_mailbox
  // Your code is here
  struct Mailbox *memz = mozz->myMailBox;
  if (memz == NULL) {
    return 0;
  } else {
    acquire_kspinlock(&memz->lk);
    while (memz->messages.lh_first != NULL) {
      struct Message *mnmn = &memz->messages.lh_first;
      LIST_REMOVE(&memz->messages, mnmn);
      kfree(mnmn);
    }
    if (memz->blockedSenders != NULL) {
      wakeup_all(&memz->blockedSenders, &memz->lk);
    }
    if (memz->blockedReceivers != NULL) {
      wakeup_all(&memz->blockedReceivers, &memz->lk);
    }
    memz->ownerID = 0;
    memz->msgsCnt = 0;
    memz->msgsMaxCnt = 0;
    memz->name[0] = '\0';
    for (int i = 0; i < MB_MAX_SENDERS; i++) {
      memz->senders[i] = 0;
    }
    for (int i = 0; i < MB_MAX_RECEIVERS; i++) {
      memz->receivers[i] = 0;
    }
    memz->messages.lh_first = NULL;
    release_kspinlock(&memz->lk);
    kfree(memz);
    mozz->myMailBox = NULL;
  }
  return 0;
}

// Comment the following line
//	panic("ipc_delete_env_mailbox() is not implemented yet...!!");

int ipc_get_mailbox(uint32 mailboxHandle, struct Mailbox **mb, uint8 connectType) {
  // TODO: [PROJECT'26.IM#5] IPC#2 - [5] ipc_get_mailbox
  // Your code is here
  // Comment the following line
  panic("ipc_get_mailbox() is not implemented yet...!!");

  /* Get a pointer to the mailbox object using the info from the given handle
   * "mb" is a return param (passed by reference)
   */
}

/*************************/
/*Kernel IPC System Calls*/
/*************************/
int sys_ipc_send(uint32 moazhandle, struct Message *moaz) {
  // TODO: [PROJECT'26.IM#4] IPC#1 - [5] sys_ipc_send
  // Your code is here
  struct Mailbox *mememe = NULL;
  if (moazhandle == 0) {
    struct Env *destmeme = NULL;
    envid2env(moaz->receiverID, &destmeme);
    mememe = destmeme->myMailBox;
  } else {
    ipc_get_mailbox(moazhandle, &mememe);
  }
  acquire_kspinlock(&mememe->lk);
  while (mememe->msgsCnt == mememe->msgsMaxCnt) {
    sleep(&mememe->blockedSenders, &mememe->lk);
  }
  release_kspinlock(mememe->lk);
  struct Message *newwmsgghehe = kmalloc(sizeof(struct Message));
  if (newwmsgghehe == NULL) {
    release_kspinlock(&mememe->lk);
    return E_MB_INV_MSG;
  }
  newwmsgghehe->senderID = moaz->senderID;
  newwmsgghehe->receiverID = moaz->receiverID;
  newwmsgghehe->type = moaz->type;
  if (moaz->type == MSG_NULL) {
    newwmsgghehe->length = 0;
  } else {
    newwmsgghehe->length = moaz->length;
    for (int i = 0; i < moaz->length; i++) {
      newwmsgghehe->data[i] = moaz->data[i];
    }
    acquire_kspinlock(&mememe->lk);
    bool found = 0;
    for (int i = 0; i < MB_MAX_SENDERS; i++) {
      if (mememe->senders[i] == moaz->senderID) {
        found = 1;
        break;
      }
    }
    if (!found) {
      release_kspinlock(&mememe->lk);
      return E_MB_INV_REQUEST;
    }
  }

  // Comment the following line
  //	panic("sys_ipc_send() is not implemented yet...!!");
  return 0;
}
int sys_ipc_receive(uint32 srcmoazhandle, struct Message *moaz) {
  // TODO: [PROJECT'26.IM#4] IPC#1 - [7] sys_ipc_receive
  // Your code is here

  struct Mailbox *mememe = NULL;
  if (srcmoazhandle == 0) {
    mememe = myEnv->myMailBox;
  } else {
    ipc_get_mailbox(srcmoazhandle, &mememe);
  }
  if (mememe == NULL) {
    return E_MB_NOT_EXIST;
  }
  acquire_kspinlock(&mememe->lk);
  bool found = 0;
  for (int i = 0; i < MB_MAX_RECEIVERS; i++) {
    if (mememe->receivers[i] == myEnv->env_id) {
      found = 1;
      break;
    }
  }
  if (!found) {
    release_kspinlock(&mememe->lk);
    return E_MB_INV_REQUEST;
  }
  while (mememe->msgsCnt == 0) {
    sleep(&mememe->blockedReceivers, &mememe->lk);
  }

  struct Message *newwmsgghehe = mememe->messages.lh_first;
  LIST_REMOVE(&mememe->messages, newwmsgghehe);
  mememe->msgsCnt--;
  if (mememe->msgsCnt == 0) {
    wakeup_all(&mememe->blockedSenders, &mememe->lk);
  } else {
    wakeup_one(&mememe->blockedSenders, &mememe->lk);
  }
  moaz->senderID = newwmsgghehe->senderID;
  moaz->receiverID = newwmsgghehe->receiverID;
  moaz->type = newwmsgghehe->type;
  if (moaz->type == MSG_NULL) {
    moaz->length = 0;
  } else {
    moaz->length = newwmsgghehe->length;
    for (int i = 0; i < moaz->length; i++) {
      moaz->data[i] = newwmsgghehe->data[i];
    }
  }
  // Comment the following line
  //	panic("sys_ipc_receive() is not implemented yet...!!");
  kfree(newwmsgghehe);
  release_kspinlock(&mememe->lk);
  return 0;
}
int sys_ipc_create_mailbox(char *mailboxName) {
  // TODO: [PROJECT'26.IM#5] IPC#2 - [1] sys_ipc_create_mailbox
  // Your code is here
  // Comment the following line
  panic("sys_ipc_create_mailbox() is not implemented yet...!!");
}

int sys_ipc_delete_mailbox(uint32 mailboxHandle) {
  // TODO: [PROJECT'26.IM#5] IPC#2 - [2] sys_ipc_delete_mailbox
  // Your code is here
  // Comment the following line
  panic("sys_ipc_delete_mailbox() is not implemented yet...!!");
}

int sys_ipc_connect(uint32 ownerID, char *mailboxName, uint8 connectType) {
  // TODO: [PROJECT'26.IM#5] IPC#2 - [3] sys_ipc_connect
  // Your code is here
  // Comment the following line
  panic("sys_ipc_connect() is not implemented yet...!!");
}

int sys_ipc_disconnect(uint32 mailboxHandle) {
  // TODO: [PROJECT'26.IM#5] IPC#2 - [4] sys_ipc_disconnect
  // Your code is here
  // Comment the following line
  panic("sys_ipc_disconnect() is not implemented yet...!!");
}

int sys_ipc_broadcast(uint32 destMailboxHandle, struct Message *msg) {
  // TODO: [PROJECT'26.IM#5] IPC#2 - [7] sys_ipc_broadcast
  // Your code is here
  // Comment the following line
  panic("sys_ipc_broadcast() is not implemented yet...!!");
}
