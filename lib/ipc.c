/*
 * ipc.c
 *
 *  Created on: Sep 28, 2026
 *      Author: HP
 */
#include <inc/syscall.h>
#include <inc/lib.h>


/********************/
/*User IPC Functions*/
/********************/
int ipc_create_data_message(uint8 *datamoaz, uint16 lengthmoaz, struct Message* msgmoaz)
{
	//TODO: [PROJECT'26.IM#4] IPC#1 - [1] ipc_create_data_message
	//Your code is here
	//validte el length ll mesg
	if (lengthmoaz == 0 || lengthmoaz > MSG_MAX_SIZE)
	{
		return E_MB_INV_MSG;
	}
	//get el type ll data
	msgmoaz->type = MSG_DATA;
	msgmoaz->length = lengthmoaz;
	//get bytes of data
	for (int i = 0; i < lengthmoaz; i++)
	{
		msgmoaz->data[i] = datamoaz[i];
	}
	return 0;
	//Comment the following line
    //	panic("ipc_create_data_message() is not implemented yet...!!");
	//Note: msg is a return param (passed by reference)
}

int ipc_send(uint32 destmailboxmoaz, struct Message *msgmoaz)
{
	//TODO: [PROJECT'26.IM#4] IPC#1 - [4] ipc_send
	//validate msg
	if (msgmoaz == NULL){
		return E_MB_OPER_FAILED;
	}
	if(msgmoaz->senderID != myEnv->env_id ){
		return E_MB_OPER_FAILED;
	}
	if(msgmoaz->type == MSG_DATA){
		if(msgmoaz->length == 0 || msgmoaz->length > MSG_MAX_SIZE){
				return E_MB_OPER_FAILED;
		}
	}
	//call kernel side after vallidetion
	return sys_ipc_send(destmailboxmoaz, msgmoaz);
	}

int ipc_receive(uint32 srcmailboxmoaz, struct Message *msgmoaz)
{
	//TODO: [PROJECT'26.IM#4] IPC#1 - [6] ipc_receive
	//Validate the message buffer before entering the kernel
	if (msgmoaz == NULL){
		return E_MB_OPER_FAILED;
	}
	if(msgmoaz->receiverID != myEnv->env_id && msgmoaz->receiverID != UINT_MAX){
		return E_MB_OPER_FAILED;
	}
	if(msgmoaz->length > MSG_MAX_SIZE){
		return E_MB_OPER_FAILED;
	}
	//after vallidation call kernell side
	return sys_ipc_receive(srcmailboxmoaz , msgmoaz);
}
int ipc_broadcast(uint32 destMailboxHandle, struct Message *msg)
{
	//TODO: [PROJECT'26.IM#5] IPC#2 - [6] ipc_broadcast


		int ret;



	        //step1: validating the message by checking the length, senderID, receiverID
		if (msg == NULL || (msg->type != MSG_NULL && msg->length > MSG_MAX_SIZE) || msg->senderID != (uint32)myEnv->env_id || msg->receiverID != UINT_MAX)
		   return E_MB_OPER_FAILED;




	        //step2: calling sys_ipc_broadcast() and panic if it returns error
		ret = sys_ipc_broadcast(destMailboxHandle, msg);
		if (ret < 0)
		   panic("ipc_broadcast failed: %d", ret);



		return ret;
	}
	//panic("ipc_broadcast() is not implemented yet...!!");



/******************************************************************************/
//TODO: [PROJECT'26.IM#5] IPC#2 - [0] GIVEN FUNCTIONS
int ipc_create_mailbox(char *mailboxName)
{
	//panic("not implemented yet!");
	//1. If env list of handles is full, print error message and return E_MB_OPER_FAILED
	if (LIST_SIZE(&(myEnv->mailboxHandles.mailbox_handles_list)) == MB_MAX_HANDLES)
	{
		cprintf_colored(TEXT_ERROR_CLR, "[%d] run out of mailbox handles! can't create more\n", myEnv->env_id);
		return E_MB_OPER_FAILED;
	}
	//2. Call sys_ipc_create_mailbox()
	int ret = sys_ipc_create_mailbox(mailboxName);
	//3. If it returns error, return E_MB_OPER_FAILED. Else, return the value (i.e. mailboxHandle)
	if (ret < 0) return E_MB_OPER_FAILED;
	return ret;
}
int ipc_delete_mailbox(uint32 mailboxHandle)
{
	//panic("not implemented yet!");
	//1. Call sys_ipc_delete_mailbox()
	int ret = sys_ipc_delete_mailbox(mailboxHandle);
	//2. If it returns error, return E_MB_OPER_FAILED. Else, return 0
	if (ret < 0) return E_MB_OPER_FAILED;
	return 0;
}
int ipc_connect(uint32 ownerID, char *mailboxName, uint8 connectType)
{
	//panic("not implemented yet!");
	//1. If type = MB_OWNER, print error message and return E_MB_OPER_FAILED
	if (connectType == MB_OWNER)
	{
		cprintf_colored(TEXT_ERROR_CLR, "[%d] is already the owner of %x mailbox! can't connect to it\n", myEnv->env_id, mailboxName);
		return E_MB_OPER_FAILED;
	}
	//2. If env list of handles is full, print error message and return E_MB_OPER_FAILED
	if (LIST_SIZE(&(myEnv->mailboxHandles.mailbox_handles_list)) == MB_MAX_HANDLES)
	{
		cprintf_colored(TEXT_ERROR_CLR, "[%d] run out of mailbox handles! can't connect more\n", myEnv->env_id);
		return E_MB_OPER_FAILED;
	}
	//3. Call sys_ipc_connect()
	int ret = sys_ipc_connect(ownerID, mailboxName, connectType);
	//4. If it returns error, return E_MB_OPER_FAILED. Else, return the value (i.e. mailboxHandle)
	if (ret < 0) return E_MB_OPER_FAILED;
	return ret;
}

int ipc_disconnect(uint32 mailboxHandle)
{
	//panic("not implemented yet!");
	//1. Call sys_ipc_disconnect()
	int ret = sys_ipc_disconnect(mailboxHandle);
	//2. If it returns error, return E_MB_OPER_FAILED. Else, return 0
	if (ret < 0) return E_MB_OPER_FAILED;
	return 0;
}
/******************************************************************************/

/***********************/
/*User IPC System Calls*/
/***********************/
int sys_ipc_connect(uint32 ownerID, char *mailboxName, uint8 type)
{
	return syscall(SYS_ipc_connect, ownerID, (uint32)mailboxName, (uint32)type, 0, 0);
}
int sys_ipc_disconnect(uint32 mailboxHandle)
{
	return syscall(SYS_ipc_disconnect, mailboxHandle, 0, 0, 0, 0);
}
int sys_ipc_create_mailbox(char *mailboxName)
{
	return syscall(SYS_ipc_create_mailbox, (uint32)mailboxName, 0, 0, 0, 0);
}
int sys_ipc_delete_mailbox(uint32 mailboxHandle)
{
	return syscall(SYS_ipc_delete_mailbox, mailboxHandle, 0, 0, 0, 0);
}
int sys_ipc_send(uint32 destMailboxHandle, struct Message *msg)
{
	return syscall(SYS_ipc_send, destMailboxHandle, (uint32)msg, 0, 0, 0);
}
int sys_ipc_receive(uint32 srcMailboxHandle, struct Message *msg)
{
	return syscall(SYS_ipc_receive, srcMailboxHandle, (uint32)msg, 0, 0, 0);
}
int sys_ipc_broadcast(uint32 destMailboxHandle, struct Message *msg)
{
	return syscall(SYS_ipc_broadcast, destMailboxHandle, (uint32)msg, 0, 0, 0);
}
