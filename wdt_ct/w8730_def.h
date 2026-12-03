/*
 * Copyright (C) 2026 Randy Lai
 * Copyright (C) 2026 Weida Hi-Tech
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

#ifndef	__W8730_DEF_H__
#define	__W8730_DEF_H__

// device working modes
// This mode only exists during ROM and fastboot. It cannot be set as the target mode.
#define W8730_MODE_INIT						0
// Normal sensing
#define W8730_MODE_SENSING					1
// The device is waiting for memory access or flash parameter read/write commands. Especially from GUI tools.
#define W8730_MODE_COMMAND					0x90
// The device is handling flash firmware erase/program commands. This mode has no return until reboot.
#define W8730_MODE_FLASH_PROGRAM			0x96

// Command 1-byte ID + 9 bytes payload
#define W8730_COMMAND9 			0x06
// Command 1-byte ID + 63 bytes payload
#define W8730_COMMAND63			0x07
// Block Access 1-byte ID + 63 bytes payload
#define W8730_BLOCK63			0x0B
// 1-byte ID + 9 bytes payload
#define W8730_PIPE9 			0x0D
// Pipe 1-byte ID + 63 bytes payload
#define W8730_PIPE63			0x0E

#define W8730_FLASH_SIZE 		(256 * 1024)
#define W8730_FLASH_PAGE_SIZE 	(256)
#define W8730_FLASH_SECTOR_SIZE (4 * 1024)
#define W8730_FLASH_SBLOCK_SIZE (32 * 1024)
#define W8730_FLASH_LBLOCK_SIZE (64 * 1024)


#define W8730_USB_MAX_PAYLOAD_SIZE			63
#define W8730_USB_SHORT_PIPE_PAYLOAD_SIZE	9
#define W8730_USB_LONG_PIPE_PAYLOAD_SIZE	63


enum W8730_IspCommandType
{
	W8730_SET_MEMORY_ADDRESS = 0xC0,
	W8730_READ_WORDS = 0xC1,
	W8730_READ_HALFWORDS = 0xC2,
	W8730_READ_BYTES = 0xC3,
	W8730_WRITE_WORDS = 0xC4,
	W8730_WRITE_HALFWORDS = 0xC5,
	W8730_WRITE_BYTES = 0xC6,
	W8730_READ_BUFFERED_RESPONSE = 0xC7,
	W8730_GET_DEVICE_INFO = 0xC8,
	W8730_GET_DEVICE_STATUS = 0xC9,
	W8730_SET_DEVICE_MODE = 0xCA,
	W8730_PING = 0xCB,
	W8730_CALL_FUNCTION = 0xCC,
	W8730_READ_PARAMETER_TABLE_INFO = 0xCD,
	W8730_REBOOT = 0xCE,

	W8730_SET_FLASH_ADDRESS = 0xD0,
	W8730_READ_FLASH = 0xD1,
	W8730_ERASE_FLASH = 0xD2,
	W8730_WRITE_FLASH = 0xD3,
	W8730_PROTECT_FLASH = 0xD4,
	W8730_CALCULATE_FLASH_CHECKSUM = 0xD5,
	W8730_READ_REGISTER = 0xDE,
	W8730_WRITE_REGISTER = 0xDF,

	W8730_SET_BLOCK_ACCESS = 0xE0,
	W8730_BLOCK_READ = 0xE1,
	W8730_BLOCK_WRITE = 0xE2,
	W8730_BLOCK_CHECKSUM = 0xE3,
	W8730_READ_PIPE = 0xE4,
	W8730_RUN_PROGRAM_FROM_BACKGROUND = 0xE5,
	W8730_ESCAPE_FROM_FLASH_MODE = 0xE6,
	W8730_BATCH_WRITE_FLASH = 0xE7,
};

enum W8730_MainCommandType
{
	W8730_STORE_PARAMETERS = 0xB1,
	W8730_APPLY_PARAMETERS = 0xB2,
	W8730_MODIFY_BUFFERED_PARAMETERS = 0xB3,
	W8730_READ_PARAMETER_PAGE = 0xB4,
};




enum W8730_DeviceStatusBits
{
	W8730_COMMAND_BUSY = 0x01,
	W8730_SOFT_RESET = 0x02,
};

enum W8730_BlockAccessDataType
{
	W8730_ParameterMap = 0x00,
	W8730_FirmwareBinary = 0x01,
	W8730_SRamBuffer = 0x02,
	W8730_Image = 0x03,
	W8730_Regions = 0x04,

	W8730_PrimaryParameter = 0x08,
	W8730_ExtendedParameter = 0x09,

	W8730_FlashBatchWrite = 0x20,
};




enum W8730_ParameterTableType
{
	W8730_Primary = 0,
	W8730_Temporary = 1,
	W8730_Current = 0xFF,
};




enum W8730_FlashProtect
{
	W8730_ProtectNone = 0,
	W8730_UnprotectAll = 0,

	W8730_ProtectLower128k = 0x0008,
	W8730_UnprotectUpper128k = 0x0008,

	W8730_ProtectUpper64k = 0x0004,
	W8730_UnprotectLower192k = 0x0004,

	W8730_ProtectUpper32k = 0x0050,             
	W8730_UnprotectLower224k = 0x0050,

	W8730_ProtectUpper4k = 0x0044,                
	W8730_UnprotectLower252k = 0x0044,

	W8730_ProtectAll256k = 0x007C,                
	W8730_UnprotectNone = 0x007C,

};

typedef	struct DevInfo_8730_t
{
	UINT32		firmware_version;
	UINT32		hardware_version;
	UINT32		serial_number;
	BYTE		max_touches;
	BYTE		firmware_revision_ext;
	BYTE		partition;
	BYTE		partition_format_revision;
	BYTE		part_number[16];
	BYTE		rom_signature[8];
	BYTE		program_name[8];
	BYTE		tracking_id[8];

} W8730_DEV_INFO;

typedef struct FlashSectionHeader_8730_t
{
	// for payload
	UINT16		Checksum;
	// only for header
	UINT16		HeaderChecksum;
	UINT32		PayloadSize;
	UINT32		Param0;
	UINT32		Param1;
} W8730_FLASH_SECTION_HEADER;

typedef struct FlashMapAddr_8730_t
{
	UINT32 		ParameterMap;
	UINT32 		MainLoader;
	UINT32		ParameterPrimary;
	UINT32 		ParameterExtended;
	UINT32 		ParameterPrivate;
} W8730_FLASH_MAP;


typedef struct ParameterTableInfo_8730_t
{
	UINT16 PMapID;
	UINT16 PrimarySector;
	UINT16 PrimarySize;
	UINT16 ExtendedSector;
	UINT16 ExtendedSize;
}W8730_PARAMETER_INFO;

typedef struct ParameterCoordinatePage_8730_t
{
	BYTE revision;
	BYTE n_cd;
	BYTE n_cs;
	BYTE transform_flags;
	BYTE CSStart;
	BYTE CDStart;
	BYTE x1;
	BYTE xn;
	BYTE y1;
	BYTE yn;
	BYTE width;    // in unit of 0.1mm
	BYTE height;   // in unit of 0.1mm
}W8730_PCT;




#endif		// __W8730_DEF_H__
