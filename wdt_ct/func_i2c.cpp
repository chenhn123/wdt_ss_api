/*
 * Copyright (C) 2017 Chen Hung-Nien
 * Copyright (C) 2017 Weida Hi-Tech
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <stdio.h>
#include <malloc.h>
#include <string.h>
#include <unistd.h>
#include <stdio.h>
#include <fcntl.h>
#include <dirent.h>
#include <errno.h>

#include "i2c-dev.h"
#include "wdt_dev_api.h"
#include "wdt_ct.h"
#include "w8755_funcs.h"
#include "w8760_funcs.h"
#include "w8790_funcs.h"
#include "w8730_funcs.h"

#define		I2C_HID_OPCODE_GET_REPORT	0x02
#define		I2C_HID_OPCODE_SET_REPORT	0x03
#define		HID_DESC_REG_OFFSET		0x20

static char		g_dev_path[64];

#define		MAX_I2C_CANDIDATE		16

typedef struct I2cCandidate {
	int		bus_no;
	BYTE		address;
	int		is_weida;	/* identified by a weida's driver or ACPI name */
	const char	*source;
} I2C_CANDIDATE;

static void add_i2c_candidate(I2C_CANDIDATE *list, int *count, int bus_no, unsigned int address,
				int is_weida, const char *source)
{
	/* 7-bit address only */
	if (address < 0x03 || address > 0x77)
		return;

	/* the same device could be found in different paths, the first one is kept */
	for (int i = 0; i < *count; i++)
		if (list[i].bus_no == bus_no && list[i].address == address)
			return;

	if (*count >= MAX_I2C_CANDIDATE)
		return;

	list[*count].bus_no = bus_no;
	list[*count].address = (BYTE) address;
	list[*count].is_weida = is_weida;
	list[*count].source = source;
	(*count)++;
}

/* find the weida's ACPI devices under all of the i2c adapters */
static void scan_i2c_acpi_devices(I2C_CANDIDATE *list, int *count)
{
	const char *sysfs_path = "/sys/bus/i2c/devices";
	char adapter_path[64];
	struct dirent *adapter, *dir;
	int bus_no;

	DIR *d = opendir(sysfs_path);
	if (!d)
		return;

	while ((adapter = readdir(d)) != NULL) {
		if (sscanf(adapter->d_name, "i2c-%d", &bus_no) != 1)
			continue;

		snprintf(adapter_path, sizeof(adapter_path), "%s/i2c-%d", sysfs_path, bus_no);
		DIR *d_adapter = opendir(adapter_path);
		if (!d_adapter)
			continue;

		while ((dir = readdir(d_adapter)) != NULL) {
			/* skip "i2c-" to get the hardware id */
			if (strncmp(dir->d_name, ACPI_NAME_HID, strlen(ACPI_NAME_HID)) == 0)
				add_i2c_candidate(list, count, bus_no, get_i2c_address_map(&dir->d_name[4]), 1, "ACPI");
		}
		closedir(d_adapter);
	}
	closedir(d);
}

/* find the devices bound to the driver, which are named as "<bus>-<addr>", ex: 2-002c */
static void scan_i2c_driver_devices(I2C_CANDIDATE *list, int *count, const char *driver, int is_weida)
{
	char driver_path[64];
	struct dirent *dir;
	int bus_no;
	unsigned int address;

	snprintf(driver_path, sizeof(driver_path), "/sys/bus/i2c/drivers/%s", driver);
	DIR *d = opendir(driver_path);
	if (!d)
		return;

	while ((dir = readdir(d)) != NULL) {
		if (sscanf(dir->d_name, "%d-%x", &bus_no, &address) != 2)
			continue;

		/* other vendors' devices use the generic drivers, too. Only take the known addresses */
		if (!is_weida && address != DEFAULT_I2C_ADDR && address != SECOND_I2C_ADDR)
			continue;

		add_i2c_candidate(list, count, bus_no, address, is_weida, driver);
	}
	closedir(d);
}

/*
 * Find the devices on the bus (-1: any) with the address (0: any).
 * The vendor id can't be used to identify the device since system vendors may use their own.
 * So the devices of the generic drivers are only taken if there is no identified one.
 */
static int find_i2c_devices(I2C_CANDIDATE *list, int bus_no, UINT32 address)
{
	int count = 0;
	int matched = 0;
	int has_weida = 0;
	int i;

	scan_i2c_acpi_devices(list, &count);
	scan_i2c_driver_devices(list, &count, "wdt87xx_i2c", 1);
	scan_i2c_driver_devices(list, &count, "wdt_ts_i2c", 1);
	scan_i2c_driver_devices(list, &count, "weida_ts", 1);
	scan_i2c_driver_devices(list, &count, "i2c_hid_of", 0);
	scan_i2c_driver_devices(list, &count, "i2c_hid", 0);

	for (i = 0; i < count; i++) {
		if ((bus_no >= 0 && list[i].bus_no != bus_no) || (address && list[i].address != address))
			continue;
		has_weida |= list[i].is_weida;
		list[matched++] = list[i];
	}

	if (!has_weida)
		return matched;

	count = matched;
	matched = 0;
	for (i = 0; i < count; i++)
		if (list[i].is_weida)
			list[matched++] = list[i];

	return matched;
}

static void print_i2c_devices(const I2C_CANDIDATE *list, int count)
{
	for (int i = 0; i < count; i++)
		printf("Found i2c device: path=/dev/i2c-%d, address=0x%02x (%s)\n",
			list[i].bus_no, list[i].address, list[i].source);
}

/* return the number of the devices, the device is only selected if there is exactly one */
int wh_i2c_scan_device(WDT_DEV* pdev)
{
	I2C_CANDIDATE list[MAX_I2C_CANDIDATE];

	if (!pdev || !pdev->pparam)
		return 0;

	pdev->dev_state = DS_ENUM;

	int count = find_i2c_devices(list, -1, pdev->pparam->i2c_address);

	print_i2c_devices(list, count);

	if (count == 0)
		printf("No I2C device found, please specify the i2c-dev path and the slave address\n");
	if (count > 1)
		printf("Please specify the i2c-dev path and/or the slave address\n");
	if (count != 1)
		return count;

	pdev->adaptor_no = list[0].bus_no;
	pdev->board_info.i2c_address = list[0].address;
	snprintf(g_dev_path, sizeof(g_dev_path), "/dev/i2c-%d", list[0].bus_no);

	return 1;
}

/* decide the slave address of the device on the specified i2c-dev path */
int wh_i2c_select_address(WDT_DEV* pdev, const char *path)
{
	I2C_CANDIDATE list[MAX_I2C_CANDIDATE];
	int bus_no;

	if (!pdev || !pdev->pparam || !path)
		return 0;

	if (pdev->pparam->i2c_address) {
		pdev->board_info.i2c_address = (BYTE) pdev->pparam->i2c_address;
		return 1;
	}

	pdev->board_info.i2c_address = DEFAULT_I2C_ADDR;

	if (sscanf(path, "/dev/i2c-%d", &bus_no) == 1) {
		int count = find_i2c_devices(list, bus_no, 0);

		if (count > 1) {
			print_i2c_devices(list, count);
			printf("Multiple devices found on %s, please specify the slave address\n", path);
			return 0;
		}
		if (count == 1) {
			pdev->board_info.i2c_address = list[0].address;
			return 1;
		}
	}

	printf("No known device on %s, use the default slave address 0x%02x\n", path, DEFAULT_I2C_ADDR);
	return 1;
}

int wh_i2c_get_device(WDT_DEV* pdev, WDT_DEVICE_INFO *pDevInfo, int flag)
{
	if (pdev && pDevInfo) {
		strcpy(pDevInfo->path, g_dev_path);
		return 1;
	}

	return 0;
}

int wh_i2c_open_device(WDT_DEV* pdev)
{
	long		fileno = 0;
	unsigned long	funcs = 0;

	if (!pdev)
		return 0;

	pdev->dev_handle = 0;

	fileno = open(pdev->dev_path, O_RDWR);
	if (fileno < 0) {
		printf("Can't open device %s\n", pdev->dev_path);
		return 0;
	}

	if (ioctl(fileno, I2C_FUNCS, &funcs) < 0) {
		printf("Can't get the i2c funcs of %s: %s\n", pdev->dev_path, strerror(errno));
		close(fileno);
		return 0;
	}

	if (!(funcs & I2C_FUNC_I2C)) {
		printf("No I2C function support on %s\n", pdev->dev_path);
		close(fileno);
		return 0;
	}

	pdev->dev_handle = (WH_HANDLE) fileno;

	return 1;
}

int wh_i2c_close_device(WDT_DEV* pdev)
{
	if (pdev && pdev->dev_handle) {
		close((long) pdev->dev_handle);
		pdev->dev_handle = 0;
		return 1;
	}

	return 0;
}

int wh_i2c_get_param_hid(WDT_DEV *pdev, BOARD_INFO *pinfo)
{
	BYTE buf[80] = {0};

	buf[0] = HID_DESC_REG_OFFSET;
	buf[1] = 0x00;

	if (!wh_i2c_xfer(pdev, pdev->board_info.i2c_address, buf, 2, (BYTE*) &pinfo->dev_hid_desc, sizeof(I2C_HID_DESC))) {
		wh_printf("failed to get hid desc\n");
		return 0;
	}

	pinfo->vid = pinfo->dev_hid_desc.wVendorID;
	pinfo->pid = pinfo->dev_hid_desc.wProductID;
	pdev->board_info.vid = pinfo->vid;
	pdev->board_info.pid = pinfo->pid;
	pdev->board_info.dev_hid_desc = pinfo->dev_hid_desc;


	return 1;
}






int wh_i2c_prepare_data(WDT_DEV *pdev, BOARD_INFO* pboard_info)
{
	BYTE				buf[80] ={0};
	BOARD_INFO			board_info;	
	int 	ret = 0;
	int 	fw_id = 0;
	int     retryF2 = 3;

	if (!pdev || !pdev->dev_handle || !pboard_info) {
		wh_printf("device ptr is null !\n");
		return 0;
	}
	wh_printf("prepare_i2c_addr %x\n", pdev->board_info.i2c_address);

	memset(&board_info, 0, sizeof(BOARD_INFO));
	board_info.i2c_address = pdev->board_info.i2c_address;

	pdev->dev_state = DS_GET_INFO;
	int get_param_hid_ret = wh_i2c_get_param_hid(pdev, &board_info);
	if(get_param_hid_ret == 0) {
		/* no response, don't send commands with the unknown registers */
		printf("No response from the i2c address 0x%02x\n", pdev->board_info.i2c_address);
		return 0;
	}
		
	

	buf[0] = VND_REQ_DEV_INFO;
	while ((retryF2 && ret <= 0) || fw_id == 0)
	{
		ret = wh_i2c_get_feature(pdev, buf, 64);	
		fw_id = get_unaligned_le32(buf + 1);
		retryF2 --;

		if (ret <= 0 || fw_id == 0) {
			pboard_info->dev_type = FW_MAYBE_ISP;	
			wh_printf("Can't get fw id, should be in ISP mode !\n");

			if ((buf[0x26] == 0x49 && buf[0x27] == 0x53 && buf[0x28] == 0x50)) {
				BYTE romSig[8];
				memset(romSig, 0, sizeof(romSig));
				wh_w8760_get_rom_signature(2, romSig);
				if(memcmp(&buf[0 + 0x18], romSig, sizeof(romSig)) == 0)
				{	
					board_info.dev_type = FW_WDT8760_2_ISP;
				}
				memset(romSig, 0, sizeof(romSig));
				wh_w8760_get_rom_signature(1, romSig);
				if(memcmp(&buf[0 + 0x18], romSig, sizeof(romSig)) == 0)
				{
					board_info.dev_type = FW_WDT8760_2_ISP;
				}
				memset(romSig, 0, sizeof(romSig));
				wh_w8760_get_rom_signature(0, romSig);
				if(memcmp(&buf[0 + 0x18], romSig, sizeof(romSig)) == 0)
				{
					board_info.dev_type = FW_WDT8760_2_ISP;
				}	
			
			} 
			if(retryF2 == 0){
				printf("Can't get fw id, should be in ISP mode !\n");
				return 0;
			}
		}
	}
	


	if (buf[0] != VND_REQ_DEV_INFO) {
		pboard_info->dev_type = FW_MAYBE_ISP;	
		printf("Firmware id packet error !\n");
		return 0;
	}

	board_info.firmware_id = fw_id;
	board_info.hardware_id = get_unaligned_le32(buf + 5);
	board_info.serial_no = get_unaligned_le32(buf + 9);

	board_info.dev_type = check_firmware_id(pdev, board_info.firmware_id);

	if(board_info.dev_type == FW_NOT_SUPPORT)
		return 0;

	

	if (board_info.dev_type & FW_WDT8790) {
		wh_w8790_parse_device_info(&board_info.dev_info.w8790_feature_devinfo, buf);

		memcpy(&pdev->board_info.dev_info.w8790_feature_devinfo, &board_info.dev_info.w8790_feature_devinfo,
			sizeof(W8790_DEV_INFO));
		if (wh_w8790_prepare_data(pdev, &board_info)){
			memcpy(pboard_info, &board_info, sizeof(BOARD_INFO));
                        return 1;

		}
	}



	if (board_info.dev_type & FW_WDT8730) {
		wh_w8730_parse_device_info(&board_info.dev_info.w8730_feature_devinfo, buf);

		memcpy(&pdev->board_info.dev_info.w8730_feature_devinfo, &board_info.dev_info.w8730_feature_devinfo,
			sizeof(W8730_DEV_INFO));
		if (!wh_w8730_prepare_data(pdev, &board_info))
			return 0;

		memcpy(pboard_info, &board_info, sizeof(BOARD_INFO));
		return 1;
	}

	if (board_info.dev_type & (FW_WDT8760_2 | FW_WDT8760_2_ISP)) {
		wh_w8760_get_feature_devinfo(&board_info.dev_info.w8760_feature_devinfo, buf);	
		
		memcpy(&pdev->board_info.dev_info.w8760_feature_devinfo, &board_info.dev_info.w8760_feature_devinfo, 
			sizeof(W8760_REPORT_FEATURE_DEVINFO));

		if (wh_w8760_prepare_data(pdev, &board_info)) {			
			memcpy(pboard_info, &board_info, sizeof(BOARD_INFO));
			return 1;
		}
	}

	buf[0] = 0xf4;
	if (!wh_i2c_get_feature(pdev, buf, 56)) 
		printf("failed to get i2c cfg\n");
	else {
		if (buf[0] != 0xf4)
			wh_printf("wrong id[0xf4] of fw response: 0x%x\n", buf[0]);
	}

	if (buf[0] == 0xf4 && (get_unaligned_le16(buf + 2) == 0x154f)) { 

		board_info.dev_type |= FW_WDT8755;

		memcpy(&board_info.sys_param, &buf[10], get_unaligned_le16(buf + 12));
		if (wh_w8755_prepare_data(pdev, &board_info, 0)) {
			memcpy(pboard_info, &board_info, sizeof(BOARD_INFO));
			return 1;
		}
	}


	memset((void*) &board_info.sys_param, 0, sizeof(SYS_PARAM));
	memcpy(pboard_info, &board_info, sizeof(BOARD_INFO));
	
	return 1;
}


int wh_i2c_tx(WDT_DEV *pdev, BYTE slave_addr, BYTE* pbuf, UINT32 buf_size)
{
	int err;
	struct i2c_rdwr_ioctl_data	i2c_rdwr_data;
	struct i2c_msg msgs[1];	
	
	if (!pbuf || !pdev) {
		wh_printf("%s : pointer is null\n", __func__);
		return 0;
	}
	
	msgs[0].addr	= slave_addr;
	msgs[0].flags	= 0; //I2C_M_IGNORE_NAK;
	msgs[0].len = buf_size;
	msgs[0].buf = (char*) pbuf;
	
	i2c_rdwr_data.msgs = msgs;
	i2c_rdwr_data.nmsgs = 1;

	err = ioctl( (long) pdev->dev_handle, I2C_RDWR, &i2c_rdwr_data);
	
	if (err < 0) {
		wh_printf("%s: ioctl operation failed: (%d)\n", __func__, err);
		wh_printf("strerror(errno): %s\n", strerror(errno));
		return 0;
	}

	
	//wh_udelay(I2C_OPERATION_DELAY_US);

	return buf_size;
}

int wh_i2c_rx(WDT_DEV *pdev, BYTE slave_addr, BYTE* pbuf, UINT32 buf_size)
{
	int err = 0;
	struct i2c_rdwr_ioctl_data	i2c_rdwr_data;
	struct i2c_msg msgs[1];

	if (!pbuf || !pdev) {
		wh_printf("%s : pointer is null\n", __func__);
		return 0;
	}

 	msgs[0].addr = slave_addr;
	msgs[0].flags = I2C_M_RD;
	msgs[0].len = buf_size;
	msgs[0].buf = (char*) pbuf;

	i2c_rdwr_data.msgs = msgs;
	i2c_rdwr_data.nmsgs = 1;
		
	err = ioctl( (long) pdev->dev_handle, I2C_RDWR, &i2c_rdwr_data);
	
	if (err < 0) {
		wh_printf("%s: ioctl operation failed: (%d)\n", __func__, err);
		wh_printf("strerror(errno): %s\n", strerror(errno));
		return 0;
	}
	
//	wh_udelay(I2C_OPERATION_DELAY_US);
	return buf_size;
}

int wh_i2c_xfer(WDT_DEV *pdev, BYTE slave_addr, BYTE* txbuf, UINT32 tx_len,
		BYTE* rxbuf, UINT32 rx_len)	
{
	int err = 0;
	struct i2c_rdwr_ioctl_data	i2c_rdwr_data;
	struct i2c_msg msgs[2];		
	
	if (!txbuf || !rxbuf || !pdev) {
		wh_printf("%s : pointer is null\n", __func__);
		return 0;
	}
		
	msgs[0].addr	= slave_addr;
	msgs[0].flags	= 0;
	msgs[0].len = tx_len;
	msgs[0].buf = (char*) txbuf;
	
	msgs[1].addr	= slave_addr;
	msgs[1].flags	= I2C_M_RD;
	msgs[1].len = rx_len;
	msgs[1].buf = (char*) rxbuf;
	
	i2c_rdwr_data.msgs = msgs;
	i2c_rdwr_data.nmsgs = 2;

	err = ioctl( (long) pdev->dev_handle, I2C_RDWR, &i2c_rdwr_data);	
	
	if (err < 0) {
		wh_printf("%s: ioctl operation failed: (%d)\n", __func__, err);
		wh_printf("strerror(errno): %s\n", strerror(errno));
		return 0;

	}
	
//	wh_udelay(I2C_OPERATION_DELAY_US);
	return 1;
}


int wh_i2c_set_feature(WDT_DEV *pdev, BYTE* buf, UINT32 buf_size)
{

	REQ_DATA* p_req_data = (REQ_DATA*) buf;
	int data_len = 0;
	BYTE cmd;
	BYTE tx_buffer[80] = {0};
	bool retryflag = true;	
	int retval = 0;

	if (buf_size > 64)
		buf_size = 64;
	
	if (!buf || !pdev) {
		wh_printf("%s : pointer is null\n", __func__);
		return 0;
	}

retry:
	data_len = 0;
	cmd = buf[0];
	tx_buffer[data_len++] = pdev->board_info.dev_hid_desc.wCommandRegister; 
	tx_buffer[data_len++] = pdev->board_info.dev_hid_desc.wCommandRegister >> 8;



	if (p_req_data->DD.report_id > 0xF) {
		if(retryflag == true)
			tx_buffer[data_len++] = 0x3F;
		else 
			tx_buffer[data_len++] = 0x30;
		tx_buffer[data_len++] = I2C_HID_OPCODE_SET_REPORT;
		tx_buffer[data_len++] = cmd;
		
	} else {
		tx_buffer[data_len++] = 0x30 | cmd;
		tx_buffer[data_len++] = I2C_HID_OPCODE_SET_REPORT;
	}
	

	
	tx_buffer[data_len++] = pdev->board_info.dev_hid_desc.wDataRegister; 
	tx_buffer[data_len++] = pdev->board_info.dev_hid_desc.wDataRegister >> 8;

	if ((pdev->board_info.dev_type & FW_WDT8755 &&
		 pdev->board_info.dev_info.w8755_dev_info.protocol_version >= 0x01000007) ||
		 (pdev->dev_state != DS_PROGRAM) )
	{
		int xfer_size = buf_size + 2;
		tx_buffer[data_len++] = (xfer_size & 0xFF);
		tx_buffer[data_len++] = ((xfer_size & 0xFF00) >> 8);
	} else {
		tx_buffer[data_len++] = (buf_size & 0xFF);
		tx_buffer[data_len++] = ((buf_size & 0xFF00) >> 8);
	}

	memcpy(&tx_buffer[data_len], buf, buf_size);

	retval = wh_i2c_tx(pdev, pdev->board_info.i2c_address, tx_buffer,
			 data_len + buf_size);	

	
	if( (buf[2] != cmd) && (retryflag == true) && (p_req_data->DD.report_id > 0xF) ) {
		retryflag = false;
		goto  retry;
	}

	return retval;
}

int wh_i2c_get_feature(WDT_DEV *pdev, BYTE* buf, UINT32 buf_size)
{
	int retval;
	REQ_DATA* p_req_data = (REQ_DATA*) buf;
	int data_len = 0;
	BYTE cmd;
	BYTE tx_buffer[10] = {0}; 
	BYTE rx_buffer[80] = {0};
	bool retryflag = true;

	if (buf_size > 64)
		buf_size = 64;

	if (!buf || !pdev) {
		wh_printf("%s : pointer is null\n", __func__);
		return 0;
	}

retry:
	data_len = 0;
	cmd = buf[0];
	tx_buffer[data_len++] = pdev->board_info.dev_hid_desc.wCommandRegister; 
	tx_buffer[data_len++] = pdev->board_info.dev_hid_desc.wCommandRegister>>8; 


	if (p_req_data->DD.report_id > 0xF)
	{
		if(retryflag == true)
			tx_buffer[data_len++] = 0x3F;
		else 
			tx_buffer[data_len++] = 0x30;
		tx_buffer[data_len++] = I2C_HID_OPCODE_GET_REPORT;
		tx_buffer[data_len++] = cmd;
	}
	else
	{
		tx_buffer[data_len++] = 0x30 | cmd;
		tx_buffer[data_len++] = I2C_HID_OPCODE_GET_REPORT;
	}

        tx_buffer[data_len++] = pdev->board_info.dev_hid_desc.wDataRegister;
        tx_buffer[data_len++] = pdev->board_info.dev_hid_desc.wDataRegister>>8;


	if (pdev->pparam->options & EXEC_I2C_REDUNDANT) {
		tx_buffer[data_len++] = 0x00;
		tx_buffer[data_len++] = 0x00;
	}

	retval = wh_i2c_xfer(pdev, pdev->board_info.i2c_address, tx_buffer, data_len, rx_buffer, buf_size + 2);
	if (!retval)
		return 0;

	UINT32 	xfer_length = rx_buffer[1];
	xfer_length = (xfer_length << 8) | rx_buffer[0];

	if (buf_size < xfer_length)
		xfer_length = buf_size;

	memcpy(buf, &rx_buffer[2], xfer_length);

	if( (rx_buffer[2] != cmd) && (retryflag == true) &&
		(p_req_data->DD.report_id > 0xF) ) {
		retryflag = false;
		goto  retry;
	}	

	return 1;
}

int wh_i2c_get_desc(WDT_DEV *pdev, BYTE desc_type, BYTE string_idx, BYTE* target_buf, UINT32 buf_size)
{
	int	retval;
	int	ret_size = 0;
	UINT16  cmd_reg = pdev->board_info.dev_hid_desc.wCommandRegister;
        UINT16  data_reg = pdev->board_info.dev_hid_desc.wDataRegister;
        char    str_txdata[10] = { (char)cmd_reg, (char)(cmd_reg>>8), 0x13, 0x0E, 0x00, (char)data_reg, (char)(data_reg>>8), 0x00, 0x00, 0x00 };
        char    desc_txdata[10] = { (char)cmd_reg, (char)(cmd_reg>>8), 0x10, 0x0E, (char)data_reg, (char)(data_reg>>8), 0x00, 0x00, 0x00, 0x00 };
	
	BYTE*	txbuf;
	int 	txlen, rxlen;
	BYTE	xfer_buffer[80] ={0}; 

	if (buf_size > 64)
		buf_size = 64;

	if (!target_buf || !pdev)	{
		wh_printf("%s : pointer is null\n", __FUNCTION__);
		return 0;
	}

	if (desc_type == GD_STRING)	{
		str_txdata[4] = string_idx;
		txlen = 7;

		txbuf = (BYTE*) str_txdata;
		rxlen = buf_size + 2;
	} else {
		desc_txdata[2] = 0x10 | (desc_type & 0xF);
		txlen = 6;
		txbuf = (BYTE*) desc_txdata;
		rxlen = buf_size;
	}

	if (pdev->pparam->options & EXEC_I2C_REDUNDANT) 
		txlen += 2;

	retval = wh_i2c_xfer(pdev, pdev->board_info.i2c_address, (BYTE*) txbuf, txlen, (BYTE*) xfer_buffer, rxlen);

	if (!retval)
		return 0;
	
	if (desc_type == GD_STRING)	{
		if (xfer_buffer[1] != 0x03) {
			printf("packet error on string id: %d\n", xfer_buffer[1]);
			return 0;
		}
	
		UINT32 	xfer_length = xfer_buffer[0] - 2;

		if (buf_size < xfer_length)
			xfer_length = buf_size;

		memcpy(target_buf, &xfer_buffer[2], xfer_length);
		ret_size = xfer_length;
	} else {
		if (xfer_buffer[0] == buf_size) {
			memcpy(target_buf, &xfer_buffer[0], buf_size);
			ret_size = buf_size;
		} else	{
			printf("packet error on desc: %x %x %x %x\n", xfer_buffer[0],
				xfer_buffer[1], xfer_buffer[2], xfer_buffer[3]);
		}
	}
	
	return ret_size;
}


