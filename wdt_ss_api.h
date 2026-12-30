/*
 * Copyright (C) 2025 Randy L.
 * Copyright (C) 2025 Weida Hi-Tech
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

#ifndef __WDT_SS_API_H__
#define __WDT_SS_API_H__
#include <stdint.h>
#include <stddef.h>


#define WDT_SS_API_VERSION_MAJOR 1
#define WDT_SS_API_VERSION_MINOR 0
#define WDT_SS_API_VERSION_PATCH 5

#define WDT_SS_API_VERSION \
    ((WDT_SS_API_VERSION_MAJOR << 16) | (WDT_SS_API_VERSION_MINOR << 8) | WDT_SS_API_VERSION_PATCH)

/* interfaces for wdt_ss_set_interface() */
#define WDT_SS_INTERFACE_HIDRAW 0
#define WDT_SS_INTERFACE_I2C    1

#ifdef __cplusplus
extern "C" {
#endif

/**
 * \brief        Retrieves the current version of the Wedia Touch firmware API.
 * \details      This function returns the version number of the firmware API 
 *               supported by the Wedia Touch controller. The version is typically 
 *               encoded as an integer (e.g., 0x010203 for version 1.2.3).
 * \return       The firmware API version number.
 */
__attribute__((visibility("default")))
int wdt_ss_get_api_version(void);

/**
 * \brief        Selects the interface used to access the Wedia Touch controller.
 * \details      The setting is process-wide and applies to all subsequent API calls.
 *               WDT_SS_INTERFACE_HIDRAW is used if this function is never called.
 *               WDT_SS_INTERFACE_I2C requires the i2c-dev kernel module (/dev/i2c-N).
 * \param intf   WDT_SS_INTERFACE_HIDRAW or WDT_SS_INTERFACE_I2C.
 * \return       Zero on success, non-zero if the interface is not supported.
 */
__attribute__((visibility("default")))
int wdt_ss_set_interface(int intf);

/**
 * \brief        Selects the I2C device if there is more than one on the system.
 * \details      The setting is process-wide and only used with WDT_SS_INTERFACE_I2C.
 *               API calls fail if multiple devices match the setting.
 * \param path   The i2c-dev path, ex: "/dev/i2c-7". NULL to scan all of the buses.
 * \param address The 7-bit slave address, ex: 0x2c. 0 to use the address found by the scan.
 * \return       Zero on success, non-zero if the path or the address is invalid.
 */
__attribute__((visibility("default")))
int wdt_ss_set_i2c_device(const char* path, unsigned int address);

/**
 * \brief        Updates the Wedia Touch controller firmware.
 * \details      This function loads the firmware binary from the specified file path and
 *               updates the firmware. It performs validation of the firmware and applies
 *               the update if valid.
 * \param path   Pointer to a null-terminated string containing the path to the firmware file.
 * \return       Zero on success, non-zero error code on failure.
 */
__attribute__((visibility("default")))
int wdt_ss_update_firmware(char* path);

/**
 * \brief        Verifies the Wedia Touch controller firmware.
 * \details      This function loads the firmware binary from the specified file path and
 *               performs validation checks to ensure the firmware integrity and compatibility.
 *               It does not apply the firmware update but confirms whether the firmware is valid.
 * \param path   Pointer to a null-terminated string containing the path to the firmware file.
 * \return       Zero if the firmware is valid, non-zero error code if verification fails.
 */
__attribute__((visibility("default")))
int wdt_ss_verify_firmware(char* path);

/**
 * \brief        Retrieves the current firmware version of the Wedia Touch controller.
 * \details      The version is returned as a 32-bit encoded integer, where the
 *               higher bytes typically represent the major, minor, and patch versions.
 *               The exact encoding scheme should be consistent with the API's versioning format.
 * \param[out]   version Pointer to a 32-bit unsigned integer to receive the firmware version.
 * \return       Zero on success, non-zero error code on failure.
 */
__attribute__((visibility("default")))
int wdt_ss_get_current_firmware_version(unsigned int* version);

/**
 * \brief        Retrieves the name of the connected Wedia Touch device.
 * \details      This function fills the provided buffer with the name of the connected device.
 *               The device name is returned as a null-terminated string. The function writes at most
 *               \p max_len bytes (including the null terminator) to the buffer.
 *               If the device name is longer than \p max_len - 1, it will be truncated.
 *
 * \param[out]   name     Pointer to a character buffer where the device name will be stored.
 * \param[in]    max_len  The maximum number of bytes that can be written to the buffer,
 *                        including the null terminator.
 *
 * \return       Zero on success, non-zero error code on failure.
 */
__attribute__((visibility("default")))
int wdt_ss_get_device_name(char* name, size_t max_len);

/**
 * \brief        Retrieves the Vendor ID (VID) and Product ID (PID) of the connected Wedia Touch device.
 * \details      This function fills the provided pointers with the USB Vendor ID and Product ID
 *               of the currently connected device. These identifiers are commonly used to distinguish
 *               between different USB devices.
 *
 * \param[out]   vid  Pointer to a 32-bit unsigned integer where the Vendor ID will be stored.
 * \param[out]   pid  Pointer to a 32-bit unsigned integer where the Product ID will be stored.
 *
 * \return       Zero on success, non-zero error code on failure.
 */
__attribute__((visibility("default")))
int wdt_ss_get_vid_pid(unsigned int* vid, unsigned int* pid);

/**
 * \brief        Retrieves the Hardware ID of the connected Wedia Touch device.
 * \details      This function fills the provided pointers with the Hardware ID
 *               of the currently connected device. These identifiers are commonly used to distinguish
 *               between different USB devices.
 *
 * \param[out]   hardware_id Pointer to a 32-bit unsigned integer where the Hardware ID will be stored.
 *
 * \return       Zero on success, non-zero error code on failure.
 */
__attribute__((visibility("default")))
int wdt_ss_get_hardware_id(unsigned int* hardware_id);

/**
 * \brief        Retrieves detailed information about the connected Wedia Touch device.
 * \details      This function fills the provided pointers with the device's
 *               Vendor ID (VID), Product ID (PID), Hardware ID, and firmware version.
 *               These identifiers are typically used for USB device recognition and compatibility checks.
 *
 * \param[out]   vid         Pointer to a 32-bit unsigned integer to receive the Vendor ID.
 * \param[out]   pid         Pointer to a 32-bit unsigned integer to receive the Product ID.
 * \param[out]   hardware_id Pointer to a 32-bit unsigned integer to receive the Hardware ID.
 * \param[out]   version     Pointer to a 32-bit unsigned integer to receive the firmware version.
 *
 * \return       Zero on success, non-zero error code on failure.
 */
__attribute__((visibility("default")))
int wdt_ss_get_device_info(unsigned int* vid, unsigned int* pid, unsigned int* hardware_id, unsigned int* version);

/**
 * \brief        Retrieves whether the device is currently in boot mode.
 * \details      Reads the device status and stores the boot mode flag in \p mode.
 *               The meaning of the value is as follows:
 *               - 0 : Device is in normal operating mode
 *               - 1 : Device is in boot mode
 *
 * \param[out]   mode  Pointer to an unsigned integer that receives the boot mode flag.
 *                     Must not be NULL.
 *
 * \return       0 on success,
 *               non-zero error code on failure.
 */
__attribute__((visibility("default")))
int wdt_ss_get_boot_mode(unsigned int *mode);




#ifdef __cplusplus
}
#endif

#endif

