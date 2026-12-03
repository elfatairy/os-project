/*
 * ipc.c
 *
 *  Created on: Sep 28, 2026
 *      Author: HP
 */
#include <kern/ipc/ipc.h>
#include <kern/cpu/cpu.h>



//==================================================================================//
//============================== GIVEN FUNCTIONS ===================================//
//==================================================================================//
/******************************************************************************/
//TODO: [PROJECT'26.IM#5] IPC#2 - [0] GIVEN FUNCTIONS
//=============================
// [1] Allocate MailboxHandle:
//=============================
//Allocate MailboxHandle object from the local storage of the given env
//Return:
//	a) if found: new MailboxHandle object
//	b) else: NULL
struct MailboxHandle* allocate_mailbox_handle(struct Env* e)
{
	struct MailboxHandle* handle = LIST_FIRST(&(e->__fmbhl__));
	if (handle == NULL) return NULL;
	LIST_REMOVE(&(e->__fmbhl__), handle);
	return handle;
}
//===========================
// [2] Free MailboxHandle:
//===========================
//Free MailboxHandle object by adding it to the local storage of the given env
void free_mailbox_handle(struct Env* e, struct MailboxHandle* mailboxHandle)
{
	if (mailboxHandle == NULL) return ;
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
int ipc_create_env_mailbox(struct Env *e, uint32 mailboxSize)
{
	//TODO: [PROJECT'26.IM#4] IPC#1 - [2] ipc_create_env_mailbox
	//Your code is here

	struct Mailbox *mb = kmalloc(sizeof(struct Mailbox));
	if (mb == NULL)
	{
		return E_NO_MEM;
	}

	//kmalloc memory is not guaranteed to be zeroed: clear everything first
	memset(mb, 0, sizeof(struct Mailbox));

	//Initialize the lock and the blocked queues before the mailbox becomes visible
	init_kspinlock(&mb->lk, "my mail box lock");
	init_channel(&mb->blockedSenders, "mailbox blocked senders");
	init_channel(&mb->blockedReceivers, "mailbox blocked receivers");

	acquire_kspinlock(&mb->lk);
	{
		mb->ownerID = e->env_id;
		mb->msgsCnt = 0;
		mb->msgsMaxCnt = mailboxSize;
		mb->name[0] = '\0';
		for (int i = 0; i < MB_MAX_SENDERS; i++)
		{
			mb->senders[i] = 0;
		}
		for (int i = 0; i < MB_MAX_RECEIVERS; i++)
		{
			mb->receivers[i] = 0;
		}
		LIST_INIT(&mb->messages);
	}
	release_kspinlock(&mb->lk);

	e->myMailBox = mb;

	//Comment the following line
    //	warn("Not Implemented Yet!");

	//Note: this function already called in initialize_environment(...)
	return 0;
}
int ipc_delete_env_mailbox(struct Env *e)
{
	//TODO: [PROJECT'26.IM#4] IPC#1 - [3] ipc_delete_env_mailbox
	//Your code is here
	struct Mailbox *mb = e->myMailBox;
	if (mb == NULL)
	{
		return 0;
	}

	acquire_kspinlock(&mb->lk);
	{
		//Free all pending messages
		while (LIST_FIRST(&mb->messages) != NULL)
		{
			struct Message *m = LIST_FIRST(&mb->messages);
			LIST_REMOVE(&mb->messages, m);
			kfree(m);
		}
		mb->msgsCnt = 0;

		//Wake up everyone blocked on this mailbox
		wakeup_all(&mb->blockedSenders);
		wakeup_all(&mb->blockedReceivers);

		//Reset the mailbox data
		mb->ownerID = 0;
		mb->msgsMaxCnt = 0;
		mb->name[0] = '\0';
		for (int i = 0; i < MB_MAX_SENDERS; i++)
		{
			mb->senders[i] = 0;
		}
		for (int i = 0; i < MB_MAX_RECEIVERS; i++)
		{
			mb->receivers[i] = 0;
		}
	}
	release_kspinlock(&mb->lk);

	//Detach from the env first, then free the mailbox object
	e->myMailBox = NULL;
	kfree(mb);

	return 0;

	//Comment the following line
   //	panic("ipc_delete_env_mailbox() is not implemented yet...!!");
}

int ipc_get_mailbox(uint32 mailboxHandle, struct Mailbox **mb, uint8 connectType)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [5] ipc_get_mailbox
	//Your code is here
	//Comment the following line
	panic("ipc_get_mailbox() is not implemented yet...!!");

	/* Get a pointer to the mailbox object using the info from the given handle
	 * "mb" is a return param (passed by reference)
	 */
}

/*************************/
/*Kernel IPC System Calls*/
/*************************/
int sys_ipc_send(uint32 destMailboxHandle, struct Message *msg)
{
	//TODO: [PROJECT'26.IM#4] IPC#1 - [5] sys_ipc_send
	//Your code is here
	if (msg == NULL)
	{
		return E_MB_OPER_FAILED;
	}

	//1. Get the destination mailbox
	struct Mailbox *mb = NULL;
	if (destMailboxHandle == 0)
	{
		//Handle 0 = local mailbox of the destination env (sender is not registered in it)
		struct Env *destEnv = NULL;
		if (envid2env(msg->receiverID, &destEnv, 0) < 0 || destEnv == NULL)
		{
			return E_MB_NOT_EXIST;
		}
		mb = destEnv->myMailBox;
	}
	else
	{
		//Non-zero handle: ipc_get_mailbox validates the handle and the registration
		int ret = ipc_get_mailbox(destMailboxHandle, &mb, MB_SENDER);
		if (ret < 0)
		{
			return ret;
		}
	}
	if (mb == NULL)
	{
		return E_MB_NOT_EXIST;
	}

	//2. Create the kernel copy of the message (before taking the lock)
	struct Message *newMsg = kmalloc(sizeof(struct Message));
	if (newMsg == NULL)
	{
		return E_NO_MEM;
	}
	memset(newMsg, 0, sizeof(struct Message));
	newMsg->senderID = msg->senderID;
	newMsg->receiverID = msg->receiverID;
	newMsg->type = msg->type;
	if (msg->type == MSG_NULL)
	{
		newMsg->length = 0;
	}
	else
	{
		if (msg->length > MSG_MAX_SIZE)
		{
			kfree(newMsg);
			return E_MB_INV_MSG;
		}
		newMsg->length = msg->length;
		for (int i = 0; i < msg->length; i++)
		{
			newMsg->data[i] = msg->data[i];
		}
	}

	//3. Wait until there is room, then enqueue (all under the mailbox lock)
	acquire_kspinlock(&mb->lk);
	while (mb->msgsCnt >= mb->msgsMaxCnt)
	{
		sleep(&mb->blockedSenders, &mb->lk);
	}
	LIST_INSERT_TAIL(&mb->messages, newMsg);
	mb->msgsCnt++;

	//4. Wake up one blocked receiver (if any)
	wakeup_one(&mb->blockedReceivers);
	release_kspinlock(&mb->lk);

	//Comment the following line
   //	panic("sys_ipc_send() is not implemented yet...!!");
	return 0;

}
int sys_ipc_receive(uint32 srcMailboxHandle, struct Message *msg)
{
	//TODO: [PROJECT'26.IM#4] IPC#1 - [7] sys_ipc_receive
	//Your code is here
	if (msg == NULL)
	{
		return E_MB_OPER_FAILED;
	}

	//1. Get the source mailbox
	struct Mailbox *mb = NULL;
	if (srcMailboxHandle == 0)
	{
		//Handle 0 = local mailbox of the current env (owner is not in receivers[])
		mb = get_cpu_proc()->myMailBox;
	}
	else
	{
		//Non-zero handle: ipc_get_mailbox validates the handle and the registration
		int ret = ipc_get_mailbox(srcMailboxHandle, &mb, MB_RECEIVER);
		if (ret < 0)
		{
			return ret;
		}
	}
	if (mb == NULL)
	{
		return E_MB_NOT_EXIST;
	}

	//2. Wait until there is a message, then dequeue it (all under the mailbox lock)
	acquire_kspinlock(&mb->lk);
	while (mb->msgsCnt == 0)
	{
		sleep(&mb->blockedReceivers, &mb->lk);
	}

	struct Message *m = LIST_FIRST(&mb->messages);
	LIST_REMOVE(&mb->messages, m);
	mb->msgsCnt--;

	//3. Wake up blocked senders: all of them if the mailbox became empty, else one
	if (mb->msgsCnt == 0)
	{
		wakeup_all(&mb->blockedSenders);
	}
	else
	{
		wakeup_one(&mb->blockedSenders);
	}
	release_kspinlock(&mb->lk);

	//4. Copy the message to the caller, then free the kernel copy
	msg->senderID = m->senderID;
	msg->receiverID = m->receiverID;
	msg->type = m->type;
	if (m->type == MSG_NULL)
	{
		msg->length = 0;
	}
	else
	{
		msg->length = m->length;
		for (int i = 0; i < msg->length; i++)
		{
			msg->data[i] = m->data[i];
		}
	}
	kfree(m);

	//Comment the following line
   //	panic("sys_ipc_receive() is not implemented yet...!!");
	return 0;
}

int sys_ipc_create_mailbox(char *mailboxName)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [1] sys_ipc_create_mailbox
	//Your code is here
	//Comment the following line
	panic("sys_ipc_create_mailbox() is not implemented yet...!!");
}

int sys_ipc_delete_mailbox(uint32 mailboxHandle)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [2] sys_ipc_delete_mailbox
	//Your code is here
	//Comment the following line
	panic("sys_ipc_delete_mailbox() is not implemented yet...!!");
}

int sys_ipc_connect(uint32 ownerID, char *mailboxName, uint8 connectType)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [3] sys_ipc_connect
	//Your code is here
	//Comment the following line
	panic("sys_ipc_connect() is not implemented yet...!!");
}

int sys_ipc_disconnect(uint32 mailboxHandle)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [4] sys_ipc_disconnect
	//Your code is here
	//Comment the following line
	panic("sys_ipc_disconnect() is not implemented yet...!!");
}

int sys_ipc_broadcast(uint32 destMailboxHandle, struct Message *msg)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [7] sys_ipc_broadcast
	//Your code is here
	//Comment the following line
	panic("sys_ipc_broadcast() is not implemented yet...!!");
}
