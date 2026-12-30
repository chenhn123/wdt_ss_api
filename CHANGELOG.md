# Changelog
All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html)

## [Unreleased]

## [1.0.10] - 2026-12-30
### Added
- Add support w8730 (device info and reset only)
- Add option -i to wdt_ct_oss to select the interface (hidraw or i2c)
- Add API:wdt_ss_set_interface
- Add option -a to wdt_ct_oss and API:wdt_ss_set_i2c_device to select the i2c device by the slave address
- Add support weida_ts and wdt_ts_i2c drivers in the i2c device scan
- Add option -l to the help message

### Changed
- Don't access the default i2c bus if no i2c device is found
- Prefer devices with weida's driver or ACPI name to those of the generic i2c-hid drivers
- Stop if multiple i2c devices are found, or the i2c device doesn't respond

### Fixed
- Fix wrong platform name shown in the device info of non-w8760 devices
- Fix handling of an empty parameter section (w8790)
- Fix unchecked results of flash erase (w8790) and checksum read (w8755, w8760, w8790) when updating firmware
- Fix possible crash on memory allocation failure and on NULL argument of wdt_ss_get_boot_mode
- Fix possible double free of firmware file data
- Fix option -d swallowing the next argument
- Fix stdin being closed when the i2c device can not be opened as an i2c-dev
- Fix crash when updating or verifying firmware on w8730, which is not supported yet
- Fix possible crash on w8790 if the firmware file can not be opened
- Fix file descriptor leaks when scanning, resetting, updating (w8790) or failing to access the device
- Fix link error of Makefile.lib (missing w8730_funcs.o)
- Fix warnings reported by Clang Static Analyzer

## [1.0.9] - 2026-02-03
### Added
- Add support muti-devices
- Add support reset

### Changed
- Update hidraw query method for scenarios with more than 16 hidraw devices

## [1.0.8] - 2026-01-30

### Changed
- Update hidraw query method for scenarios with more than 16 hidraw devices


## [1.0.7] - 2026-01-28

### Changed
- Add message to sync WEIDA proprietary tool

## [1.0.6] - 2026-01-02

### Added
- Add message for muti-devices
### Fixed
- Fixed typo


## [1.0.5] - 2025-12-17
### Added
- Add wdt_ct_oss to the project.



## [1.0.4] - 2025-10-23
### Added
- Add API:wdt_ss_get_boot_mode
### Removed
- Remove unused option and function.


## [1.0.3] - 2025-10-20
### Added
- Add API:wdt_ss_get_hardware_id.
- Add API:wdt_ss_get_device_info.
### Removed
- Remove unused option and function.





