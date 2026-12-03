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
<<<<<<< HEAD
#include <kern/conc/channel.h>
#include <kern/mem/kheap.h>
    == == ==
    =
#include <kern/cpu/cpu.h>

        >>>>>>> c647b524e039f2bf814ed8acc5222da27ad86118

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
        struct MailboxHandle *
        allocate_mailbox_handle(struct Env * e) {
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
int ipc_create_env_mailbox(struct Env *e, uint32 mailboxSize) {
  // TODO: [PROJECT'26.IM#4] IPC#1 - [2] ipc_create_env_mailbox
  // Your code is here

  struct Mailbox *mb = kmalloc(sizeof(struct Mailbox));
  if (mb == NULL) {
    return E_NO_MEM;
  }

  // kmalloc memory is not guaranteed to be zeroed: clear everything first
  memset(mb, 0, sizeof(struct Mailbox));

  // Initialize the lock and the blocked queues before the mailbox becomes visible
  init_kspinlock(&mb->lk, "my mail box lock");
  init_channel(&mb->blockedSenders, "mailbox blocked senders");
  init_channel(&mb->blockedReceivers, "mailbox blocked receivers");

  acquire_kspinlock(&mb->lk);
  {
    mb->ownerID = e->env_id;
    mb->msgsCnt = 0;
    mb->msgsMaxCnt = mailboxSize;
    mb->name[0] = '\0';
    for (int i = 0; i < MB_MAX_SENDERS; i++) {
      mb->senders[i] = 0;
    }
    for (int i = 0; i < MB_MAX_RECEIVERS; i++) {
      mb->receivers[i] = 0;
    }
    LIST_INIT(&mb->messages);
  }
  release_kspinlock(&mb->lk);

  e->myMailBox = mb;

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
<<<<<<< HEAD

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
  == == == =
               int ipc_delete_env_mailbox(struct Env * e) {
    // TODO: [PROJECT'26.IM#4] IPC#1 - [3] ipc_delete_env_mailbox
    // Your code is here
    struct Mailbox *mb = e->myMailBox;
    if (mb == NULL) {
      return 0;
    }

    acquire_kspinlock(&mb->lk);
    {
      // Free all pending messages
      while (LIST_FIRST(&mb->messages) != NULL) {
        struct Message *m = LIST_FIRST(&mb->messages);
        LIST_REMOVE(&mb->messages, m);
        kfree(m);
      }
      mb->msgsCnt = 0;

      // Wake up everyone blocked on this mailbox
      wakeup_all(&mb->blockedSenders);
      wakeup_all(&mb->blockedReceivers);

      // Reset the mailbox data
      mb->ownerID = 0;
      mb->msgsMaxCnt = 0;
      mb->name[0] = '\0';
      for (int i = 0; i < MB_MAX_SENDERS; i++) {
        mb->senders[i] = 0;
      }
      for (int i = 0; i < MB_MAX_RECEIVERS; i++) {
        mb->receivers[i] = 0;
      }
    }
    release_kspinlock(&mb->lk);

    // Detach from the env first, then free the mailbox object
    e->myMailBox = NULL;
    kfree(mb);

    return 0;

    // Comment the following line
    //	panic("ipc_delete_env_mailbox() is not implemented yet...!!");
  }

  int ipc_get_mailbox(uint32 mailboxHandle, struct Mailbox * *mb, uint8 connectType) {
    // TODO: [PROJECT'26.IM#5] IPC#2 - [5] ipc_get_mailbox
    struct Env *cur_env = get_cpu_proc();
    struct MailboxHandle *handle;
    uint32 handleVA = mailboxHandle | 0x80000000;
    struct Mailbox *m;
    uint32 id = (uint32)cur_env->env_id;

    if (mb == NULL)
      return E_MB_INV_REQUEST;
    *mb = NULL;

    LIST_FOREACH(handle, &cur_env->mailboxHandles.mailbox_handles_list, MailboxHandle) {
      if ((uint32)handle == handleVA)
        break;
    }

    if (handle == NULL || handle->mailboxVA == 0)
      return E_MB_NOT_EXIST;

    m = (struct Mailbox *)handle->mailboxVA;

    if (connectType == MB_OWNER) {
      if (m->ownerID != id)
        return E_MB_INV_OWNER;
    } else if (connectType == MB_SENDER) {
      bool ok = (m->ownerID == id);
      for (int i = 0; !ok && i < MB_MAX_SENDERS; ++i) {
        if (m->senders[i] == id)
          ok = 1;
      }
      if (!ok)
        return E_MB_INV_REQUEST;
    } else if (connectType == MB_RECEIVER) {
      bool ok = (m->ownerID == id);
      for (int i = 0; !ok && i < MB_MAX_RECEIVERS; ++i) {
        if (m->receivers[i] == id)
          ok = 1;
      }
      if (!ok)
        return E_MB_INV_REQUEST;
    } else {
      return E_MB_INV_REQUEST;
    }

    *mb = m;
    return 0;

    // panic("ipc_get_mailbox() is not implemented yet...!!");

>>>>>>> c647b524e039f2bf814ed8acc5222da27ad86118
  }

  /*************************/
  /*Kernel IPC System Calls*/
  /*************************/
<<<<<<< HEAD
  int sys_ipc_send(uint32 moazhandle, struct Message * moaz) {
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
    == == == =
                 int sys_ipc_send(uint32 destMailboxHandle, struct Message * msg) {
      // TODO: [PROJECT'26.IM#4] IPC#1 - [5] sys_ipc_send
      // Your code is here
      if (msg == NULL) {
        return E_MB_OPER_FAILED;
      }

      // 1. Get the destination mailbox
      struct Mailbox *mb = NULL;
      if (destMailboxHandle == 0) {
        // Handle 0 = local mailbox of the destination env (sender is not registered in it)
        struct Env *destEnv = NULL;
        if (envid2env(msg->receiverID, &destEnv, 0) < 0 || destEnv == NULL) {
          return E_MB_NOT_EXIST;
        }
        mb = destEnv->myMailBox;
      } else {
        // Non-zero handle: ipc_get_mailbox validates the handle and the registration
        int ret = ipc_get_mailbox(destMailboxHandle, &mb, MB_SENDER);
        if (ret < 0) {
          return ret;
        }
      }
      if (mb == NULL) {
        return E_MB_NOT_EXIST;
      }

      // 2. Create the kernel copy of the message (before taking the lock)
      struct Message *newMsg = kmalloc(sizeof(struct Message));
      if (newMsg == NULL) {
        return E_NO_MEM;
      }
      memset(newMsg, 0, sizeof(struct Message));
      newMsg->senderID = msg->senderID;
      newMsg->receiverID = msg->receiverID;
      newMsg->type = msg->type;
      if (msg->type == MSG_NULL) {
        newMsg->length = 0;
      } else {
        if (msg->length > MSG_MAX_SIZE) {
          kfree(newMsg);
          return E_MB_INV_MSG;
        }
        newMsg->length = msg->length;
        for (int i = 0; i < msg->length; i++) {
          newMsg->data[i] = msg->data[i];
        }
      }

      // 3. Wait until there is room, then enqueue (all under the mailbox lock)
      acquire_kspinlock(&mb->lk);
      while (mb->msgsCnt >= mb->msgsMaxCnt) {
        sleep(&mb->blockedSenders, &mb->lk);
      }
      LIST_INSERT_TAIL(&mb->messages, newMsg);
      mb->msgsCnt++;

      // 4. Wake up one blocked receiver (if any)
      wakeup_one(&mb->blockedReceivers);
      release_kspinlock(&mb->lk);

      // Comment the following line
      //	panic("sys_ipc_send() is not implemented yet...!!");
      return 0;
>>>>>>> c647b524e039f2bf814ed8acc5222da27ad86118

      // Comment the following line
      //	panic("sys_ipc_send() is not implemented yet...!!");
      return 0;
    }
<<<<<<< HEAD
    int sys_ipc_receive(uint32 srcmoazhandle, struct Message * moaz) {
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

    int sys_ipc_broadcast(uint32 destMailboxHandle, struct Message * msg) {
      // TODO: [PROJECT'26.IM#5] IPC#2 - [7] sys_ipc_broadcast
      // Your code is here
      // Comment the following line
      panic("sys_ipc_broadcast() is not implemented yet...!!");
      == == == =
                   int sys_ipc_receive(uint32 srcMailboxHandle, struct Message * msg) {
        // TODO: [PROJECT'26.IM#4] IPC#1 - [7] sys_ipc_receive
        // Your code is here
        if (msg == NULL) {
          return E_MB_OPER_FAILED;
        }

        // 1. Get the source mailbox
        struct Mailbox *mb = NULL;
        if (srcMailboxHandle == 0) {
          // Handle 0 = local mailbox of the current env (owner is not in receivers[])
          mb = get_cpu_proc()->myMailBox;
        } else {
          // Non-zero handle: ipc_get_mailbox validates the handle and the registration
          int ret = ipc_get_mailbox(srcMailboxHandle, &mb, MB_RECEIVER);
          if (ret < 0) {
            return ret;
          }
        }
        if (mb == NULL) {
          return E_MB_NOT_EXIST;
        }

        // 2. Wait until there is a message, then dequeue it (all under the mailbox lock)
        acquire_kspinlock(&mb->lk);
        while (mb->msgsCnt == 0) {
          sleep(&mb->blockedReceivers, &mb->lk);
        }

        struct Message *m = LIST_FIRST(&mb->messages);
        LIST_REMOVE(&mb->messages, m);
        mb->msgsCnt--;

        // 3. Wake up blocked senders: all of them if the mailbox became empty, else one
        if (mb->msgsCnt == 0) {
          wakeup_all(&mb->blockedSenders);
        } else {
          wakeup_one(&mb->blockedSenders);
        }
        release_kspinlock(&mb->lk);

        // 4. Copy the message to the caller, then free the kernel copy
        msg->senderID = m->senderID;
        msg->receiverID = m->receiverID;
        msg->type = m->type;
        if (m->type == MSG_NULL) {
          msg->length = 0;
        } else {
          msg->length = m->length;
          for (int i = 0; i < msg->length; i++) {
            msg->data[i] = m->data[i];
          }
        }
        kfree(m);

        // Comment the following line
        //	panic("sys_ipc_receive() is not implemented yet...!!");
        return 0;
      }

      int sys_ipc_create_mailbox(char *mailboxName) {
        // TODO: [PROJECT'26.IM#5] IPC#2 - [1] sys_ipc_create_mailbox

        struct Env *e = get_cpu_proc();
        struct Mailbox *mailbox;
        struct Mailbox *mb;
        struct MailboxHandle *h;
        if (mailboxName == NULL)
          return E_MB_INV_REQUEST;

        LIST_FOREACH(mb, &mailbox_list, Mailbox) {
          if (mb->ownerID == (uint32)e->env_id && strncmp(mb->name, mailboxName, NAMELEN - 1) == 0)
            return E_MB_EXIST;
        }

        if (LIST_SIZE(&mailbox_list) >= MB_MAX_LIST_SIZE)
          return E_MB_LIST_FULL;

        h = allocate_mailbox_handle(e);
        if (h == NULL)
          return E_MB_HANDLES_FULL;

        mailbox = kmalloc(sizeof(struct Mailbox));
        if (mailbox == NULL) {
          free_mailbox_handle(e, h);
          return E_NO_MEM;
        }

        memset(mailbox, 0, sizeof(struct Mailbox));
        mailbox->ownerID = (uint32)e->env_id;
        strncpy(mailbox->name, mailboxName, NAMELEN - 1);
        mailbox->name[NAMELEN - 1] = '\0';
        LIST_INIT(&mailbox->messages);
        mailbox->msgsCnt = 0;
        mailbox->msgsMaxCnt = MB_MAX_MESSAGES;
        init_channel(&mailbox->blockedSenders, "blockedSenders");
        init_channel(&mailbox->blockedReceivers, "blockedReceivers");
        init_kspinlock(&mailbox->lk, "mailbox lock");

        h->mailboxVA = (uint32)mailbox;
        h->connectionType = MB_OWNER;

        LIST_INSERT_TAIL(&mailbox_list, mailbox);

        acquire_kspinlock(&e->mailboxHandles.handleslock);
        LIST_INSERT_TAIL(&e->mailboxHandles.mailbox_handles_list, h);
        release_kspinlock(&e->mailboxHandles.handleslock);
        return ((uint32)h) & 0x7fffffff;

        // panic("sys_ipc_create_mailbox() is not implemented yet...!!");
      }

      int sys_ipc_delete_mailbox(uint32 mailboxHandle) {
        // TODO: [PROJECT'26.IM#5] IPC#2 - [2] sys_ipc_delete_mailbox
        struct Mailbox *mb;
        struct Env *env;
        struct Message *msg;
        struct MailboxHandle *h;
        struct MailboxHandle *next_h;
        struct Env *blocked_env;
        struct Env *cur_env = get_cpu_proc();

        if (mailboxHandle == 0)
          return E_MB_NOT_EXIST;

        int ret = ipc_get_mailbox(mailboxHandle, &mb, MB_OWNER);
        if (ret != 0)
          return ret;

        while ((msg = LIST_FIRST(&mb->messages)) != NULL) {
          LIST_REMOVE(&mb->messages, msg);
          kfree(msg);
        }

        for (int i = 0; i < MB_MAX_SENDERS; i++) {
          if (mb->senders[i] == 0)
            continue;

          if (envid2env((int32)mb->senders[i], &env, 0) == 0) {
            h = LIST_FIRST(&env->mailboxHandles.mailbox_handles_list);
            while (h != NULL) {
              next_h = LIST_NEXT(h);
              if (h->mailboxVA == (uint32)mb) {
                acquire_kspinlock(&env->mailboxHandles.handleslock);
                LIST_REMOVE(&env->mailboxHandles.mailbox_handles_list, h);
                release_kspinlock(&env->mailboxHandles.handleslock);
                free_mailbox_handle(env, h);
              }

              h = next_h;
            }
          }
        }

        for (int i = 0; i < MB_MAX_RECEIVERS; i++) {
          if (mb->receivers[i] == 0)
            continue;

          if (envid2env((int32)mb->receivers[i], &env, 0) == 0) {
            h = LIST_FIRST(&env->mailboxHandles.mailbox_handles_list);
            while (h != NULL) {
              next_h = LIST_NEXT(h);
              if (h->mailboxVA == (uint32)mb) {
                acquire_kspinlock(&env->mailboxHandles.handleslock);
                LIST_REMOVE(&env->mailboxHandles.mailbox_handles_list, h);
                release_kspinlock(&env->mailboxHandles.handleslock);
                free_mailbox_handle(env, h);
              }

              h = next_h;
            }
          }
        }

        LIST_FOREACH(blocked_env, &mb->blockedSenders.queue, Env) {
          msg = kmalloc(sizeof(struct Message));
          if (msg == NULL)
            panic("Cannot allocate mailbox deletion message");

          memset(msg, 0, sizeof(struct Message));
          msg->senderID = (uint32)cur_env->env_id;
          msg->receiverID = (uint32)blocked_env->env_id;
          msg->type = MSG_SEND_INV_MB;

          acquire_kspinlock(&blocked_env->myMailBox->lk);
          LIST_INSERT_TAIL(&blocked_env->myMailBox->messages, msg);
          blocked_env->myMailBox->msgsCnt++;
          release_kspinlock(&blocked_env->myMailBox->lk);
        }

        LIST_FOREACH(blocked_env, &mb->blockedReceivers.queue, Env) {
          msg = kmalloc(sizeof(struct Message));
          if (msg == NULL)
            panic("Cannot allocate mailbox deletion message");

          memset(msg, 0, sizeof(struct Message));
          msg->senderID = (uint32)cur_env->env_id;
          msg->receiverID = (uint32)blocked_env->env_id;
          msg->type = MSG_RCV_INV_MB;

          acquire_kspinlock(&blocked_env->myMailBox->lk);
          LIST_INSERT_TAIL(&blocked_env->myMailBox->messages, msg);
          blocked_env->myMailBox->msgsCnt++;
          release_kspinlock(&blocked_env->myMailBox->lk);
        }

        wakeup_all(&mb->blockedSenders);
        wakeup_all(&mb->blockedReceivers);

        h = LIST_FIRST(&cur_env->mailboxHandles.mailbox_handles_list);
        while (h != NULL) {
          next_h = LIST_NEXT(h);
          if (h->mailboxVA == (uint32)mb) {
            acquire_kspinlock(&cur_env->mailboxHandles.handleslock);
            LIST_REMOVE(&cur_env->mailboxHandles.mailbox_handles_list, h);
            release_kspinlock(&cur_env->mailboxHandles.handleslock);
            free_mailbox_handle(cur_env, h);
          }
          h = next_h;
        }

        LIST_REMOVE(&mailbox_list, mb);

        memset(mb, 0, sizeof(struct Mailbox));

        kfree(mb);

        return 0;

        // panic("sys_ipc_delete_mailbox() is not implemented yet...!!");
      }

      int sys_ipc_connect(uint32 ownerID, char *mailboxName, uint8 connectType) {
        // TODO: [PROJECT'26.IM#5] IPC#2 - [3] sys_ipc_connect
        struct Env *cur_env = get_cpu_proc();
        struct Mailbox *mb;
        struct MailboxHandle *handle;
        int ret = 0;
        uint32 id;

        if (cur_env == NULL || mailboxName == NULL || (connectType != MB_SENDER && connectType != MB_RECEIVER))
          return E_MB_INV_REQUEST;

        id = (uint32)cur_env->env_id;

        LIST_FOREACH(mb, &mailbox_list, Mailbox) {
          if (mb->ownerID == ownerID && strncmp(mb->name, mailboxName, NAMELEN - 1) == 0)
            break;
        }

        if (mb == NULL)
          return E_MB_NOT_EXIST;

        if (id == mb->ownerID)
          return E_MB_INV_REQUEST;

        handle = allocate_mailbox_handle(cur_env);
        if (handle == NULL)
          return E_MB_HANDLES_FULL;

        acquire_kspinlock(&mb->lk);
        {

          for (int i = 0; i < MB_MAX_SENDERS; ++i) {
            if (mb->senders[i] == id)
              ret = E_MB_ENV_CONNECTED;
          }
          for (int i = 0; i < MB_MAX_RECEIVERS; ++i) {
            if (mb->receivers[i] == id)
              ret = E_MB_ENV_CONNECTED;
          }

          if (ret == 0) {
            ret = E_MB_OPER_FAILED;

            if (connectType == MB_SENDER) {
              for (int i = 0; i < MB_MAX_SENDERS; ++i) {
                if (mb->senders[i] == 0) {
                  mb->senders[i] = id;
                  ret = 0;
                  break;
                }
              }
            } else {
              for (int i = 0; i < MB_MAX_RECEIVERS; ++i) {
                if (mb->receivers[i] == 0) {
                  mb->receivers[i] = id;
                  ret = 0;
                  break;
                }
              }
            }
          }
        }
        release_kspinlock(&mb->lk);

        if (ret != 0) {
          free_mailbox_handle(cur_env, handle);
          return ret;
        }

        handle->mailboxVA = (uint32)mb;
        handle->connectionType = connectType;

        acquire_kspinlock(&cur_env->mailboxHandles.handleslock);
        LIST_INSERT_TAIL(&cur_env->mailboxHandles.mailbox_handles_list, handle);
        release_kspinlock(&cur_env->mailboxHandles.handleslock);

        return ((uint32)handle) & 0x7fffffff;
      }

      int sys_ipc_disconnect(uint32 mailboxHandle) {
        // TODO: [PROJECT'26.IM#5] IPC#2 - [4] sys_ipc_disconnect
        struct Env *cur_env = get_cpu_proc();
        struct MailboxHandle *handle;
        struct Mailbox *mb;
        uint32 handleVA = mailboxHandle | 0x80000000;
        int ret;

        LIST_FOREACH(handle, &cur_env->mailboxHandles.mailbox_handles_list,
                     MailboxHandle) {
          if ((uint32)handle == handleVA)
            break;
        }
        if (handle == NULL)
          return E_MB_NOT_EXIST;

        if (handle->connectionType == MB_OWNER)
          return E_MB_INV_REQUEST;

        ret = ipc_get_mailbox(mailboxHandle, &mb, handle->connectionType);
        if (ret == E_MB_NOT_EXIST)
          return E_MB_NOT_EXIST;
        if (ret < 0)
          return E_MB_INV_REQUEST;

        acquire_kspinlock(&mb->lk);
        {
          if (handle->connectionType == MB_SENDER) {
            for (int i = 0; i < MB_MAX_SENDERS; ++i) {
              if (mb->senders[i] == (uint32)cur_env->env_id) {
                mb->senders[i] = 0;
                break;
              }
            }
          } else if (handle->connectionType == MB_RECEIVER) {
            for (int i = 0; i < MB_MAX_RECEIVERS; ++i) {
              if (mb->receivers[i] == (uint32)cur_env->env_id) {
                mb->receivers[i] = 0;
                break;
              }
            }
          } else {
            release_kspinlock(&mb->lk);
            return E_MB_INV_REQUEST;
          }
        }
        release_kspinlock(&mb->lk);

        acquire_kspinlock(&cur_env->mailboxHandles.handleslock);
        LIST_REMOVE(&cur_env->mailboxHandles.mailbox_handles_list, handle);
        release_kspinlock(&cur_env->mailboxHandles.handleslock);

        free_mailbox_handle(cur_env, handle);
        return 0;
        // panic("sys_ipc_disconnect() is not implemented yet...!!");
      }

      int sys_ipc_broadcast(uint32 destMailboxHandle, struct Message * msg) {
        // TODO: [PROJECT'26.IM#5] IPC#2 - [7] sys_ipc_broadcast
        struct Env *cur_env = get_cpu_proc();
        struct Mailbox *mb;
        int ret;
        int failed = 0;

        if (msg == NULL)
          return E_MB_INV_REQUEST;

        ret = ipc_get_mailbox(destMailboxHandle, &mb, MB_SENDER);
        if (ret < 0)
          return ret;

        for (int i = 0; i < MB_MAX_RECEIVERS; ++i) {
          struct Env *receiver = NULL;
          struct Message *new_msg;
          uint32 rid = mb->receivers[i];
          uint32 len;

          if (rid == 0)
            continue;

          if (envid2env((int32)rid, &receiver, 0) < 0 || receiver->myMailBox == NULL) {
            failed++;
            continue;
          }

          len = msg->length;
          if (len > sizeof(new_msg->data))
            len = sizeof(new_msg->data);

          new_msg = kmalloc(sizeof(struct Message));
          if (new_msg == NULL) {
            failed++;
            continue;
          }
          memset(new_msg, 0, sizeof(struct Message));
          new_msg->senderID = (uint32)cur_env->env_id;
          new_msg->receiverID = rid;
          new_msg->type = msg->type;
          if (msg->type == MSG_NULL) {
            new_msg->length = 0;
          } else {
            new_msg->length = len;
            memcpy(new_msg->data, msg->data, len);
          }

          acquire_kspinlock(&receiver->myMailBox->lk);
          {

            if (receiver->myMailBox->msgsCnt >= receiver->myMailBox->msgsMaxCnt) {
              release_kspinlock(&receiver->myMailBox->lk);
              kfree(new_msg);
              failed++;
              continue;
            }

            LIST_INSERT_TAIL(&receiver->myMailBox->messages, new_msg);
            receiver->myMailBox->msgsCnt++;
            wakeup_one(&receiver->myMailBox->blockedReceivers);
          }
          release_kspinlock(&receiver->myMailBox->lk);
        }

        return failed;

        // panic("sys_ipc_broadcast() is not implemented yet...!!");
>>>>>>> c647b524e039f2bf814ed8acc5222da27ad86118
      }
