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
int ipc_create_env_mailbox(struct Env *eeee, uint32 mailboxsizemoaz)
{
	//TODO: [PROJECT'26.IM#4] IPC#1 - [2] ipc_create_env_mailbox
	//Your code is here
	//allocate by using kamalloc
	struct Mailbox *mbmoaz = kmalloc(sizeof(struct Mailbox));
	// check if it didn't allocate successfullly
	if (mbmoaz == NULL)
	{
		return E_NO_MEM;
	}
	//if it allocate then intiallize
	else{
		init_kspinlock(&mbmoaz->lk, "my mail box lock");
		acquire_kspinlock(&mbmoaz->lk);
		init_channel(&mbmoaz->blockedSenders, "mailbox blocked senders");
		init_channel(&mbmoaz->blockedReceivers, "mailbox blocked receivers");
		mbmoaz->ownerID = eeee->env_id;
		mbmoaz->msgsCnt = 0;
		mbmoaz->msgsMaxCnt = mailboxsizemoaz;
		for (int i = 0; i < MB_MAX_SENDERS; i++)
		{
			mbmoaz->name[i] = '\0';
		}
		for (int i = 0; i < MB_MAX_SENDERS; i++)
		{
			mbmoaz->senders[i] = 0;
		}
		for (int i = 0; i < MB_MAX_RECEIVERS; i++)
		{
			mbmoaz->receivers[i] = 0;
		}
		LIST_INIT(&mbmoaz->messages);
		release_kspinlock(&mbmoaz->lk);
	}
	eeee->myMailBox = mbmoaz;
	//Comment the following line
    //	warn("Not Implemented Yet!");
	//Note: this function already called in initialize_environment(...)
	return 0;
}
int ipc_delete_env_mailbox(struct Env *eeee)
{
	//TODO: [PROJECT'26.IM#4] IPC#1 - [3] ipc_delete_env_mailbox
	//Your code is here
	//take the mail you want to delete
	struct Mailbox *mbmoaz = eeee->myMailBox;
	if (mbmoaz == NULL)
	{
		return 0;
	}
	else
	{
	   acquire_kspinlock(&mbmoaz->lk);
       //1st free all messsages
		while (LIST_FIRST(&mbmoaz->messages) != NULL)
		{
	    	struct Message *m = LIST_FIRST(&mbmoaz->messages);
			LIST_REMOVE(&mbmoaz->messages, m);
			kfree(m);
		}
		//count=0
		mbmoaz->msgsCnt = 0;
		//wake all blocked senders an recieviers
		wakeup_all(&mbmoaz->blockedSenders);
		wakeup_all(&mbmoaz->blockedReceivers);
		//reset all members of mailboxs
		mbmoaz->ownerID = 0;
		mbmoaz->msgsMaxCnt = 0;
		for (int i = 0; i < MB_MAX_SENDERS; i++)
		{
			mbmoaz->name[i] = '\0';
		}
		for (int i = 0; i < MB_MAX_SENDERS; i++)
		{
			mbmoaz->senders[i] = 0;
		}
		for (int i = 0; i < MB_MAX_RECEIVERS; i++)
		{
			mbmoaz->receivers[i] = 0;
		}
		release_kspinlock(&mbmoaz->lk);
	}
	//free el object for mailbox
	eeee->myMailBox = NULL;
	kfree(mbmoaz);
	return 0;
	//Comment the following line
   //	panic("ipc_delete_env_mailbox() is not implemented yet...!!");
}

int ipc_get_mailbox(uint32 mailboxHandle, struct Mailbox **mb, uint8 connectType)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [5] ipc_get_mailbox
	 struct Env *cur_env = get_cpu_proc();
	 struct MailboxHandle *handle;
	 uint32 handleVA = mailboxHandle | 0x80000000;
	 struct Mailbox *m;
	 uint32 id = (uint32)cur_env->env_id;

	 if (mb == NULL)
		return E_MB_INV_REQUEST;
	 *mb = NULL;

	 LIST_FOREACH(handle, &cur_env->mailboxHandles.mailbox_handles_list, MailboxHandle){
	      if ((uint32)handle == handleVA)
	         break;
	      }

	 if (handle == NULL || handle->mailboxVA == 0)
	    return E_MB_NOT_EXIST;

	 m = (struct Mailbox *)handle->mailboxVA;

	 if (connectType == MB_OWNER){
		if (m->ownerID != id)
		           return E_MB_INV_OWNER;
	 }
	 else if (connectType == MB_SENDER){
		bool ok = (m->ownerID == id);
		for (int i = 0; !ok && i < MB_MAX_SENDERS; ++i){
		    if (m->senders[i] == id)
		       ok = 1;
		}
		if (!ok)
		   return E_MB_INV_REQUEST;
	 }
	 else if (connectType == MB_RECEIVER){
		bool ok = (m->ownerID == id);
		for (int i = 0; !ok && i < MB_MAX_RECEIVERS; ++i){
		    if (m->receivers[i] == id)
		       ok = 1;
		}
		if (!ok)
		   return E_MB_INV_REQUEST;
	 }
	 else{
		return E_MB_INV_REQUEST;
	 }

	 *mb = m;
	 return 0;

	//panic("ipc_get_mailbox() is not implehia bta5d mented yet...!!");

}

/*************************/
/*Kernel IPC System Calls*/
/*************************/
int sys_ipc_send(uint32 desthandlemoaz, struct Message *msgmoaz)
{
	//TODO: [PROJECT'26.IM#4] IPC#1 - [5] sys_ipc_semsgmoaznd
	//Your code is here
	//check if msg is null then error
	if (msgmoaz == NULL)
	{
		return E_MB_OPER_FAILED;
	}
	//if not create mailbox
	struct Mailbox *moazmailbox = NULL;
	//search & check handlle
	if (desthandlemoaz == 0)
	{
		struct Env *destenvmoaz = NULL;
		//check error before assigning and return error
		if (envid2env(msgmoaz->receiverID, &destenvmoaz, 0) < 0 || destenvmoaz == NULL)
		{
			return E_MB_NOT_EXIST;
		}
        //not error then equalizee
		moazmailbox = destenvmoaz->myMailBox;
	}
	//get mail box if hande != zero
	else
	{
		int moazz = ipc_get_mailbox(desthandlemoaz, &moazmailbox, MB_SENDER);
		if (moazz < 0)
		{
			return moazz;
		}
	}
	if (moazmailbox == NULL)
	{
		return E_MB_NOT_EXIST;
	}
	//create msg
	struct Message *newmsgmoaz = kmalloc(sizeof(struct Message));
	//msg i
	if (newmsgmoaz == NULL)
	{
		return E_NO_MEM;
	}
	newmsgmoaz->senderID = msgmoaz->senderID;
	newmsgmoaz->receiverID = msgmoaz->receiverID;
	newmsgmoaz->type = msgmoaz->type;
	for(int i=0; i<MSG_MAX_SIZE;i++)
	{
		newmsgmoaz->data[i]=0;
	}
	if (msgmoaz->type == MSG_NULL)
	{
		newmsgmoaz->length = 0;
	}
	else
	{
		if (msgmoaz->length > MSG_MAX_SIZE)
		{
			kfree(newmsgmoaz);
			return E_MB_INV_MSG;
		}
		newmsgmoaz->length = msgmoaz->length;
		for (int i = 0; i < msgmoaz->length; i++)
		{
			newmsgmoaz->data[i] = msgmoaz->data[i];
		}
	}
	//secure uor data
	acquire_kspinlock(&moazmailbox->lk);
	// if sender not found
	if(desthandlemoaz !=0){
		bool haysender = (moazmailbox->ownerID == get_cpu_proc()->env_id);
		for(int i=0;!haysender && i<MB_MAX_SENDERS;i++)
		{
			if(moazmailbox->senders[i]==get_cpu_proc()->env_id)
			{
				haysender=1;
				break;
			}
		}
		if(haysender==0)
		{
			release_kspinlock(&moazmailbox->lk);
			kfree(newmsgmoaz);
			return E_MB_INV_REQUEST;
		}
	}
	//if u reach msg max sleep
	while (moazmailbox->msgsCnt >= moazmailbox->msgsMaxCnt)
	{
		sleep(&moazmailbox->blockedSenders, &moazmailbox->lk);
	}
    //add new msg and wake
	LIST_INSERT_TAIL(&moazmailbox->messages, newmsgmoaz);
	moazmailbox->msgsCnt++;
	wakeup_one(&moazmailbox->blockedReceivers);
	release_kspinlock(&moazmailbox->lk);
	 //Comment the following line
    //	panic("sys_ipc_send() is not implemented yet...!!");
	return 0;
}

int sys_ipc_receive(uint32 srchandlemoaz, struct Message *msgmoaz)
{
	//TODO: [PROJECT'26.IM#4] IPC#1 - [7] sys_ipc_receive
	//Your code is here
	if (msgmoaz == NULL)
	{
		return E_MB_OPER_FAILED;
	}
	//get mailbox
	struct Mailbox *moazmailbox = NULL;
	//if handle ==0
	if (srchandlemoaz == 0)
	{
		moazmailbox = get_cpu_proc()->myMailBox;
	}
	// if handle !=0
	else
	{
		int moaz = ipc_get_mailbox(srchandlemoaz, &moazmailbox, MB_RECEIVER);
		if (moaz < 0)
		{
			return moaz;
		}
	}
	if (moazmailbox == NULL)
	{
		return E_MB_NOT_EXIST;
	}
	//sleep when there's msg
	acquire_kspinlock(&moazmailbox->lk);
	while (moazmailbox->msgsCnt == 0)
	{
		sleep(&moazmailbox->blockedReceivers, &moazmailbox->lk);
	}

	struct Message *mem = LIST_FIRST(&moazmailbox->messages);
	LIST_REMOVE(&moazmailbox->messages, mem);
	moazmailbox->msgsCnt--;
	//wake all
	if (moazmailbox->msgsCnt == 0)
	{
		wakeup_all(&moazmailbox->blockedSenders);
	}
	else
	{
		wakeup_one(&moazmailbox->blockedSenders);
	}
	release_kspinlock(&moazmailbox->lk);
    //copy andd free
	msgmoaz->senderID = mem->senderID;
	msgmoaz->receiverID = mem->receiverID;
	msgmoaz->type = mem->type;
	if (mem->type == MSG_NULL)
	{
		msgmoaz->length = 0;
	}
	else
	{
		msgmoaz->length = mem->length;
		for (int i = 0; i < msgmoaz ->length; i++)
		{
			msgmoaz->data[i] = mem->data[i];
		}
	}
	kfree(mem);
	//Comment the following line
   //	panic("sys_ipc_receive() is not implemented yet...!!");
	return 0;
}

int sys_ipc_create_mailbox(char *mailboxName)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [1] sys_ipc_create_mailbox

	 struct Env *e = get_cpu_proc();
	 struct Mailbox *mailbox;
	 struct Mailbox *mb;
	 struct MailboxHandle *h;
	 if (mailboxName == NULL)
		return E_MB_INV_REQUEST;

	 LIST_FOREACH(mb, &mailbox_list, Mailbox){
	     if (mb->ownerID == (uint32)e->env_id && strncmp(mb->name, mailboxName, NAMELEN - 1) == 0)
		return E_MB_EXIST;
	 }

	 if (LIST_SIZE(&mailbox_list) >= MB_MAX_LIST_SIZE)
	    return E_MB_LIST_FULL;

	 h = allocate_mailbox_handle(e);
	 if (h == NULL)
	    return E_MB_HANDLES_FULL;

	 mailbox = kmalloc(sizeof(struct Mailbox));
	 if (mailbox == NULL){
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

	//panic("sys_ipc_create_mailbox() is not implemented yet...!!");
}

int sys_ipc_delete_mailbox(uint32 mailboxHandle)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [2] sys_ipc_delete_mailbox
	 struct Mailbox* mb;
	 struct Env* env;
	 struct Message* msg;
	 struct MailboxHandle *h;
	 struct MailboxHandle *next_h;
	 struct Env *blocked_env;
	 struct Env *cur_env = get_cpu_proc();

	 if(mailboxHandle == 0)
	   return E_MB_NOT_EXIST;

	 int ret = ipc_get_mailbox(mailboxHandle, &mb, MB_OWNER);
	 if (ret != 0)
	    return ret;

	 while ((msg = LIST_FIRST(&mb->messages)) != NULL)
	 {
	    LIST_REMOVE(&mb->messages, msg);
	    kfree(msg);
	 }

	 for (int i = 0; i < MB_MAX_SENDERS; i++){
	   if (mb->senders[i] == 0)
	      continue;

	   if (envid2env((int32)mb->senders[i], &env, 0) == 0){
	      h = LIST_FIRST(&env->mailboxHandles.mailbox_handles_list);
	      while (h != NULL){
		 next_h = LIST_NEXT(h);
	         if (h->mailboxVA == (uint32)mb){
		    acquire_kspinlock(&env->mailboxHandles.handleslock);
		    LIST_REMOVE(&env->mailboxHandles.mailbox_handles_list, h);
		    release_kspinlock(&env->mailboxHandles.handleslock);
	            free_mailbox_handle(env, h);
		 }

		 h = next_h;
	      }
	   }
	 }

	 for (int i = 0; i < MB_MAX_RECEIVERS; i++){
	   if (mb->receivers[i] == 0)
	      continue;

	   if (envid2env((int32)mb->receivers[i], &env, 0) == 0){
	      h = LIST_FIRST(&env->mailboxHandles.mailbox_handles_list);
	      while (h != NULL){
		 next_h = LIST_NEXT(h);
	         if (h->mailboxVA == (uint32)mb){
		    acquire_kspinlock(&env->mailboxHandles.handleslock);
		    LIST_REMOVE(&env->mailboxHandles.mailbox_handles_list, h);
		    release_kspinlock(&env->mailboxHandles.handleslock);
	            free_mailbox_handle(env, h);
		 }

		 h = next_h;
	      }
	   }
	 }

	 LIST_FOREACH(blocked_env, &mb->blockedSenders.queue, Env){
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

	 LIST_FOREACH(blocked_env, &mb->blockedReceivers.queue, Env){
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
	 while (h != NULL)
	 {
		next_h = LIST_NEXT(h);
		if (h->mailboxVA == (uint32)mb)
		{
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

	//panic("sys_ipc_delete_mailbox() is not implemented yet...!!");
}

int sys_ipc_connect(uint32 ownerID, char *mailboxName, uint8 connectType)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [3] sys_ipc_connect
		struct Env *cur_env = get_cpu_proc();
		struct Mailbox *mb;
		struct MailboxHandle *handle;
		int ret = 0;
		uint32 id;

		if (cur_env == NULL || mailboxName == NULL || (connectType != MB_SENDER && connectType != MB_RECEIVER))
			return E_MB_INV_REQUEST;

		id = (uint32)cur_env->env_id;

		LIST_FOREACH(mb, &mailbox_list, Mailbox)
		{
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

		acquire_kspinlock(&mb->lk);{

			for (int i = 0; i < MB_MAX_SENDERS; ++i){
				if (mb->senders[i] == id)
				   ret = E_MB_ENV_CONNECTED;
			}
			for (int i = 0; i < MB_MAX_RECEIVERS; ++i){
				if (mb->receivers[i] == id)
				   ret = E_MB_ENV_CONNECTED;
			}

			if (ret == 0){
				ret = E_MB_OPER_FAILED;

				if (connectType == MB_SENDER){
					for (int i = 0; i < MB_MAX_SENDERS; ++i){
						if (mb->senders[i] == 0){
						   mb->senders[i] = id;
						   ret = 0;
						   break;}
					}
				}
				else{
					for (int i = 0; i < MB_MAX_RECEIVERS; ++i){
						if (mb->receivers[i] == 0){
						   mb->receivers[i] = id;
						   ret = 0;
						   break;}
					}
				}
			}
		}
		release_kspinlock(&mb->lk);

		if (ret != 0){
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

int sys_ipc_disconnect(uint32 mailboxHandle)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [4] sys_ipc_disconnect
	 struct Env *cur_env = get_cpu_proc();
	 struct MailboxHandle *handle;
	 struct Mailbox *mb;
	 uint32 handleVA = mailboxHandle | 0x80000000;
	 int ret;

	 LIST_FOREACH(handle, &cur_env->mailboxHandles.mailbox_handles_list,
			MailboxHandle)
	 {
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

	 acquire_kspinlock(&mb->lk);{
			if (handle->connectionType == MB_SENDER){
				for (int i = 0; i < MB_MAX_SENDERS; ++i){
					if (mb->senders[i] == (uint32)cur_env->env_id){
					   mb->senders[i] = 0;
					   break;}
				}
			}
			else if(handle->connectionType == MB_RECEIVER){
				for (int i = 0; i < MB_MAX_RECEIVERS; ++i){
					if (mb->receivers[i] == (uint32)cur_env->env_id){
					   mb->receivers[i] = 0;
					   break;}
				}
			}
	                else{
	                     release_kspinlock(&mb->lk);
	                     return E_MB_INV_REQUEST; }
		}
		release_kspinlock(&mb->lk);

	 acquire_kspinlock(&cur_env->mailboxHandles.handleslock);
	 LIST_REMOVE(&cur_env->mailboxHandles.mailbox_handles_list, handle);
	 release_kspinlock(&cur_env->mailboxHandles.handleslock);

	 free_mailbox_handle(cur_env, handle);
	 return 0;
	//panic("sys_ipc_disconnect() is not implemented yet...!!");
}

int sys_ipc_broadcast(uint32 destMailboxHandle, struct Message *msg)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [7] sys_ipc_broadcast
	 struct Env *cur_env = get_cpu_proc();
	 struct Mailbox *mb;
	 int ret;
	 int failed = 0;

	 if (msg == NULL)
		return E_MB_INV_REQUEST;

	 ret = ipc_get_mailbox(destMailboxHandle, &mb, MB_SENDER);
	 if (ret < 0)
	    return ret;

	 for (int i = 0; i < MB_MAX_RECEIVERS; ++i){
	     struct Env *receiver = NULL;
	     struct Message *new_msg;
	     uint32 rid = mb->receivers[i];
	     uint32 len;

	     if (rid == 0)
	        continue;

	     if (envid2env((int32)rid, &receiver, 0) < 0 || receiver->myMailBox == NULL){
		failed++;
		continue;
	     }

	     len = msg->length;
	     if (len > sizeof(new_msg->data))
		len = sizeof(new_msg->data);

	     new_msg = kmalloc(sizeof(struct Message));
	     if (new_msg == NULL){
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

		if (receiver->myMailBox->msgsCnt >= receiver->myMailBox->msgsMaxCnt){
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

	//panic("sys_ipc_broadcast() is not implemented yet...!!");
}
