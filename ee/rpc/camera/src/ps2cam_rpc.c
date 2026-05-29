/*
  _____     ___ ____
   ____|   |    ____|      PSX2 OpenSource Project
  |     ___|   |____       (c) 2004-2005 Lion | (psxdever@hotmail.com)
*/

/**
 * @file
 * PS2CAM.irx rpc client
 */

#include <tamtypes.h>
#include <kernel.h>
#include <sifrpc.h>
#include <stdio.h>
#include <string.h>
#include "../include/ps2cam_rpc.h"



#define PS2_CAM_RPC_ID		0x00FD000 +2



static int					CamInited = 0;
static SifRpcClientData_t	cdata			__attribute__((aligned(64)));
static char					data[1024]		__attribute__((aligned(64)));
static char					campacket[896]	__attribute__((aligned(64)));

ee_sema_t compSema;

int sem;




int PS2CamInit(int mode)
{
	int				ret=0;
	int				*buf;
	// unsigned int i;
	// int timeout = 100000;

	if(CamInited)return 0;

	sceSifInitRpc(0);

	while (((ret = sceSifBindRpc(&cdata, PS2_CAM_RPC_ID, 0)) >= 0) && (cdata.server == NULL))
		nopdelay();

	nopdelay();



	if (ret < 0)return ret;



	buf		= (int *)&data[0];
	buf[0]	= mode;

	printf("bind done\n");

	sceSifCallRpc(&cdata, PS2CAM_RPC_INITIALIZE, 0, (void*)(&data[0]),4,(void*)(&data[0]),4,0,0);
	nopdelay();

	CamInited = 1;

printf("init done\n");


	compSema.init_count = 1;
	compSema.max_count = 1;
	compSema.option = 0;
	sem = CreateSema(&compSema);

printf("sema done\n");

	return buf[0];
}





int PS2CamGetIRXVersion(void)
{
	int *ret;

	ret = (int *)&data[0];

	sceSifCallRpc(&cdata, PS2CAM_RPC_GETIRXVERSION, 0, (void*)(&data[0]),4,(void*)(&data[0]),4,0,0);
	nopdelay();

	return ret[0];
}





int PS2CamGetDeviceCount(void)
{
	int *ret;

	ret = (int *)&data[0];

	sceSifCallRpc(&cdata, PS2CAM_RPC_GETDEVCOUNT, 0, (void*)(&data[0]),4,(void*)(&data[0]),4,0,0);
	nopdelay();

	return ret[0];
}





int PS2CamOpenDevice(int device_index)
{
	int *ret;

	ret = (int *)&data[0];

	ret[0] = device_index;

	sceSifCallRpc(&cdata, PS2CAM_RPC_OPENDEVICE, 0, (void*)(&data[0]),4,(void*)(&data[0]),4,0,0);

	return ret[0];
}




int PS2CamCloseDevice(int handle)
{
	int *ret;

	ret = (int *)&data[0];

	ret[0] = handle;

	sceSifCallRpc(&cdata, PS2CAM_RPC_CLOSEDEVICE, 0, (void*)(&data[0]),4,(void*)(&data[0]),4,0,0);

	return ret[0];
}





int PS2CamGetDeviceStatus(int handle)
{
	int *ret;


	ret = (int *)&data[0];

	ret[0] = handle;


	sceSifCallRpc(&cdata, PS2CAM_RPC_GETDEVSTATUS, 0, (void*)(&data[0]),4,(void*)(&data[0]),4,0,0);
	nopdelay();

	return ret[0];
}




int PS2CamGetDeviceInfo(int handle, PS2CAM_DEVICE_INFO *info)
{
	int					*ret;
	PS2CAM_DEVICE_INFO	*iop_info;

	ret			= (int *)&data[0];
	iop_info	= (PS2CAM_DEVICE_INFO *)&ret[1];

	ret[0] = handle;

	memcpy(iop_info, info, info->ssize);

	sceSifCallRpc(&cdata, PS2CAM_RPC_GETDEVINFO, 0, (void*)(&data[0]),info->ssize+4,(void*)(&data[0]),info->ssize+4,0,0);
	nopdelay();

	memcpy(info, iop_info, iop_info->ssize);

	return ret[0];
}





int PS2CamSetDeviceBandwidth(int handle, char bandwidth)
{
	int *ret;

	ret = (int *)&data[0];

	ret[0] = handle;
	ret[1] = bandwidth;



	sceSifCallRpc(&cdata, PS2CAM_RPC_SETDEVBANDWIDTH, 0, (void*)(&data[0]),4,(void*)(&data[0]),4,0,0);
	nopdelay();

	return ret[0];
}






int PS2CamReadPacket(int handle)
{
	int *ret;
	int *iop_addr;

	WaitSema(sem);

	ret = (int *)&data[0];

	ret[0] = handle;

	sceSifCallRpc(&cdata, PS2CAM_RPC_READPACKET, 0, (void*)(&data[0]),4,(void*)(&data[0]),4*2,0,0);


	if(ret[0] < 0) return ret[0];


	DI();
	ee_kmode_enter();

	iop_addr = (int *)(0xbc000000+ret[1]);

	memcpy(&campacket[0],iop_addr, ret[0]);

	ee_kmode_exit();
	EI();

	//if i add a printf here, the ps2 will exit to sony's explorer
	SignalSema(sem);
	return ret[0];
}




int PS2CamSetLEDMode(int handle, int mode)
{
	int *ret;

	ret = (int *)&data[0];

	ret[0] = handle;
	ret[1] = mode;

	sceSifCallRpc(&cdata, PS2CAM_RPC_SETLEDMODE, 0, (void*)(&data[0]),4,(void*)(&data[0]),4,0,0);

	return ret[0];
}



int PS2CamSetDeviceConfig(int handle, PS2CAM_DEVICE_CONFIG *cfg)
{
	int *ret;

	ret = (int *)&data[0];

	ret[0] = handle;

	memcpy(&ret[1], cfg, cfg->ssize);

	sceSifCallRpc(&cdata, PS2CAM_RPC_SETDEVCONFIG, 0, (void*)(&data[0]), 4+cfg->ssize,(void*)(&data[0]),4+cfg->ssize,0,0);

	return ret[0];
}



int PS2CamExtractFrame(int handle, char *buffer, int bufsize)
{
	int *ret;

	ret = (int *)&data[0];

	ret[0] = handle;
	ret[1] = (int)buffer;
	ret[2] = bufsize;

	sceSifCallRpc(&cdata, PS2CAM_RPC_EXTRACTFRAME, 0, (void*)(&data[0]),4*3,(void*)(&data[0]),4,0,0);

	if(ret[0] > 0)
	{
		InvalidDCache(buffer, buffer + ret[0]);
	}

	return ret[0];
}



