# USB Boot Utility — User Guide

This guide describes how to use the USB Boot Tool CLI to load bootloader, System Manager, and A-Core images, as well as flash eMMC partitions and xSPI NOR flash onto the sl2610 device.

---

## Table of Contents

- [1. Overview](#1-overview)
- [2. Prerequisites](#2-prerequisites)
  - [2.1 Software Requirements](#21-software-requirements)
  - [2.2 Python Packages](#22-python-packages)
- [3. Script Invocation Format](#3-script-invocation-format)
- [4. Supported Operations (`--op`)](#4-supported-operations---op)
- [5. Operation Details & Usage](#5-operation-details--usage)
  - [5.1 Run SPK](#51-run-spk-mandatory-first-step)
  - [5.2 Read Bootloader Version](#52-read-bootloader-version)
  - [5.3 Read System Manager (SM) Version](#53-read-system-manager-sm-version)
  - [5.4 Run System Manager (SM)](#54-run-system-manager-sm)
  - [5.5 Run A-Core Software](#55-run-a-core-software)
- [6. eMMC Flashing Service](#6-emmc-flashing-service)
  - [6.1 Required Directory Structure](#61-required-directory-structure)
  - [6.2 Flash All Partitions](#62-flash-all-partitions)
  - [6.3 Flash Only System Manager](#63-flash-only-system-manager)
- [7. xSPI Flashing Service](#7-xspi-flashing-service)
  - [7.1 Required Input](#71-required-input)
  - [7.2 Flash xSPI Image](#72-flash-xspi-image-recommended-xspi-sm)
  - [7.3 Read JEDEC Chip ID](#73-read-jedec-chip-id)
  - [7.4 Chip Erase](#74-chip-erase)
  - [7.5 Read xSPI Flash to File](#75-read-xspi-flash-to-file)
- [8. Running on WSL (Windows)](#8-running-on-wsl-windows)
  - [8.1 Additional Prerequisites](#81-additional-prerequisites)
  - [8.2 USB CDC VID:PID Reference](#82-usb-cdc-vidpid-reference)
  - [8.3 Flashing Workflow Overview](#83-flashing-workflow-overview)
  - [8.4 Step-by-Step: Bind & Flash](#84-step-by-step-bind--flash)
  - [8.5 Quick Reference — Command Sequence](#85-quick-reference--command-sequence)
  - [8.6 Important Notes](#86-important-notes)

---

## 1. Overview

The USB Boot Utility is a Python-based command-line tool used for:

- Loading keys and SPK
- Running M52 Bootloader
- Running System Manager (SM) firmware
- Running A-Core software
- Flashing eMMC (GPT, Boot partitions, and User partitions)
- Flashing xSPI NOR flash (full image program, read-back, chip erase, JEDEC ID)

The tool communicates with the target over USB CDC (Serial) and supports automatic port detection based on VID/PID.

---

## 2. Prerequisites

### 2.1 Software Requirements

- Python 3.13 or later

### 2.2 Python Packages

```bash
pip install pyserial
```

---

## 3. Script Invocation Format

```bash
python usb_boot_tool.py --op <operation> [additional arguments]
```

> **Note:** The USB boot tool auto-detects the USB CDC port.

---

## 4. Supported Operations (`--op`)

| Operation    | Description                          |
|--------------|--------------------------------------|
| `run-spk`    | Upload keys, SPK, and M52 bootloader |
| `version-bl` | Read M52 Bootloader version          |
| `version-sm` | Read System Manager version          |
| `run-sm`     | Load and run System Manager firmware |
| `run-acore`  | Load and run A-Core software         |
| `emmc`       | Flash eMMC (GPT + partitions)        |
| `emmc-sm`    | Update only the System Manager image on eMMC |
| `xspi-sm`    | Program a xSPI binary to xSPI NOR flash (init → upload → erase → write → read-back) |
| `xspi-jedec-id`  | Read the 24-bit JEDEC chip ID from the xSPI flash |
| `xspi-chip-erase`| Erase the entire xSPI flash chip |
| `xspi-read`  | Read a region of xSPI flash and save it to a file |

---

## 5. Operation Details & Usage

### 5.1 Run SPK

Uploads the following files:

```bash
python usb_boot_tool.py --op run-spk
```

- `key.bin`
- `spk.bin`
- `m52bl.bin`

---

### 5.2 Read Bootloader Version

```bash
python usb_boot_tool.py --op version-bl
```

**Internal flow:**

1. Runs SPK
2. Queries Bootloader version

---

### 5.3 Read System Manager (SM) Version

**Required argument:** `--sm`

```bash
python usb_boot_tool.py --op version-sm –sm <path to sysmgr.subimg.gz>
```

**Internal flow:**

1. Run SPK
2. Run SM
3. Query SM version

---

### 5.4 Run System Manager (SM)

**Required argument:** `--sm`

```bash
python usb_boot_tool.py --op run-sm --sm <path_to_sysmgr.subimg>
```

**Example:**

```bash
python usb_boot_tool.py --op run-sm --sm sysmgr.subimg
```

**Internal flow:**

1. Run SPK
2. Run SM

---

### 5.5 Run A-Core Software

**Required arguments:** `--bl`, `--tzk`, and `--sm`

```bash
python usb_boot_tool.py --op run-acore \
--sm <path_to_sysmgr.subimg> \
--bl <path_to_bl.subimg> \
--tzk <path_to_tzk.subimg>
```

**Example:**

```bash
python usb_boot_tool.py --op run-acore --sm sysmgr.subimg.gz --bl bl.subimg --tzk tzk.subimg
```

**Internal flow:**

1. Run SPK
2. Run SM
3. Load BL → Execute
4. Load TZK → Execute

---

## 6. eMMC Flashing Service

### 6.1 Required Directory Structure

The image directory must contain:

```
eMMCimg/
├── emmc_part_list
├── emmc_image_list
├── gpt.bin
└── *.subimg.gz
```

> **Note:** The eMMC flash service requires [5.4 Run System Manager](#54-run-system-manager-sm) to be executed beforehand.

---

### 6.2 Flash All Partitions

```bash
python usb_boot_tool.py --op emmc --img-dir <path_to_eMMCimg>
```

**Internal flow:**

1. Parses `emmc_part_list`
2. Parses `emmc_image_list`

**Automatically flashes:**

- GPT
- Boot partitions (`b1`, `b2`)
- User partitions (`sd1`, `sd2`, ...)

> **Note:** To flash a specific partition, keep only the corresponding partition info in `emmc_image_list`.

---

### 6.3 Flash Only System Manager

**Required arguments:** `--sm` and `--sm-image`

```bash
python usb_boot_tool.py --op emmc-sm \
--sm <path to USB sysmgr.subimg.gz> \
--sm-image <path to sysmgr.subimg.gz to be flashed>
```

**Example:**

```bash
python usb_boot_tool.py --op emmc-sm --sm sysmgr.subimg.gz --sm-image sysmgr.subimg.gz
```

---

## 7. xSPI Flashing Service

The xSPI flashing service programs a NOR flash image (`spi.bin`) to the device's xSPI flash. The tool drives the firmware xSPI service to initialise, upload to RAM, erase, write, and read back the flash region.

### 7.1 Required Input

The xSPI image is generated by the SRSDK image generator and is found at:

```
<app-dir>/out/image/XSPIimg/spi.bin
```

This is a flash image whose layout is described by `tools/image_gen/sl2610/xspi.pt`.

---

### 7.2 Flash xSPI Image

**Required argument:** `--spi-img`
**Optional arguments:** `--keys`, `--spk`, `--m52bl`, `--sm` (default to the files bundled next to `usb_boot_tool.py`; override as needed)

```bash
python usb_boot_tool.py --op xspi-sm --spi-img <path_to_spi.bin>
```

**Example:**

```bash
python usb_boot_tool.py --op xspi-sm \
  --spi-img examples/system_manager/out/image/XSPIimg/spi.bin
```

Override the bundled defaults when flashing from your application's `out/image/` directory:

```bash
python usb_boot_tool.py --op xspi-sm \
  --keys   <path>/key.bin \
  --spk    <path>/spk.bin \
  --m52bl  <path>/m52bl.bin \
  --sm     <path>/sysmgr.subimg \
  --spi-img <path>/spi.bin
```

**Internal flow:**

1. Run SPK (uploads `key.bin`, `spk.bin`, `m52bl.bin`)
2. Run SM (uploads and starts System Manager)
3. xSPI flash sequence:
   1. `XSPI_SVC_INIT` — initialise the xSPI flash driver
   2. Upload `spi.bin` to RAM at the A-Core load address
   3. `XSPI_SVC_ERASE` — erase the flash region covering the image
   4. `XSPI_SVC_WRITE` — program flash from the RAM buffer
   5. `XSPI_SVC_READ`  — read back and save to `xspi_readback.bin` (override with `--read-out`)

---

### 7.3 Read JEDEC Chip ID

Reads the 24-bit JEDEC ID of the attached xSPI NOR device — useful for verifying part identity.

```bash
python usb_boot_tool.py --op xspi-jedec-id
```

**Internal flow:**

1. Run SPK
2. Run SM
3. `XSPI_SVC_INIT`
4. `XSPI_SVC_JEDEC_ID` — print the 24-bit JEDEC ID (e.g. `JEDEC ID: 0xEF6018`)

---

### 7.4 Chip Erase

Erases the **entire** xSPI flash chip.

```bash
python usb_boot_tool.py --op xspi-chip-erase
```

> **Note:** Chip erase may take up to 60 seconds depending on flash size. The tool waits with `XSPI_OP_TIMEOUT = 1500 s`.

---

### 7.5 Read xSPI Flash to File

Dump a region of xSPI flash to a local file on the host.

**Required argument:** `--read-size`
**Optional arguments:** `--read-offset` (default `0x0`), `--read-out` (default `xspi_readback.bin`)

```bash
python usb_boot_tool.py --op xspi-read \
  --read-offset 0x0 \
  --read-size   0x100000 \
  --read-out    dump.bin
```

**Example — dump the first 1 MB:**

```bash
python usb_boot_tool.py --op xspi-read --read-size 0x100000 --read-out first_1mb.bin
```

---

## 8. Running on WSL (Windows)

When running the USB Boot Tool inside WSL, the USB CDC device must be forwarded from Windows into the Linux environment using `usbipd`. The device re-enumerates at different stages of flashing, so the bind and attach steps must be repeated accordingly.

### 8.1 Additional Prerequisites

| Requirement | Notes |
|---|---|
| **usbipd-win** installed on Windows | Required to forward USB devices to WSL |
| **WSL** set up and running | Ubuntu or any compatible distro |
| **Python 3** and **pyserial** available in WSL | Must be accessible from the WSL terminal |

> **Tip:** To verify usbipd is installed, run `usbipd --version` in a Windows terminal.

---

### 8.2 USB CDC VID:PID Reference

The device presents different USB identities at different flashing stages:

| Stage | VID | PID | Description |
|---|---|---|---|
| Initial Boot & BL Flash | `0x06CB` | `0x019E` | Device in bootloader mode (used for SPK, BL, keys upload) |
| After SM Flash | `0xCAFE` | `0x4002` | System Manager (SM) is running |

---

### 8.3 Flashing Workflow Overview

```
[Device in BL mode]
       │
       ▼
 Step 1: Bind & Attach 0x06CB:0x019E  (Admin Windows Terminal)
       │
       ▼
 Step 2: Flash SPK  →  python usb_boot_tool.py --op run-spk
       │
       ▼
 Step 3: Device re-enumerates as 0x06CB:0x019E (M52BL CDC)
         Bind & Attach again
       │
       ▼
 Step 4: Flash SM   →  python usb_boot_tool.py --op run-sm --sm <path>
       │
       ▼
 Step 5: Device re-enumerates as 0xCAFE:0x4002 (SM CDC)
         Bind & Attach
       │
       ▼
 Step 6: Flash eMMC →  python usb_boot_tool.py --op emmc --img-dir <path>
```

> For xSPI flashing, use `--op xspi-sm --spi-img <path_to_spi.bin>`. It performs SPK + SM + xSPI in a single call, so Steps 4–6 above collapse into one command.

---

### 8.4 Step-by-Step: Bind & Flash

#### Step 1 — Identify the USB Device (BL Flash CDC)

Open a **Windows Terminal as Administrator** and list connected USB devices:

```powershell
usbipd list
```

Look for the device with VID:PID `06CB:019E`. Note its `BUSID` (e.g., `2-4`).

---

#### Step 2 — Bind the BL Flash CDC

Still in the **Administrator Windows Terminal**:

```powershell
usbipd bind --busid <bus_id> --force
```

> **Note:** `--force` is required to override any existing driver binding.

---

#### Step 3 — Attach the Device to WSL

Open a **second Windows Terminal** (no admin required) and attach the bound device:

```powershell
usbipd attach --wsl --busid <bus_id>
```

Verify the device is visible inside WSL:

```bash
# Run inside WSL
lsusb | grep "06cb"
```

---

#### Step 4 — Flash the SPK Image

```bash
python usb_boot_tool.py --op run-spk
```

**Expected output:**
```
Uploading key.bin...
Uploading spk.bin...
Uploading m52bl.bin...
SPK/BL upload complete!
```

---

#### Step 5 — Re-bind & Attach M52BL CDC

After the SPK flash, the device re-enumerates (still as `0x06CB:0x019E`, now as M52BL CDC). Repeat bind and attach:

```powershell
# In Admin Windows Terminal
usbipd bind --busid <bus_id> --force

# In second Windows Terminal
usbipd attach --wsl --busid <bus_id>
```

> **Check:** Run `usbipd list` again if the `BUSID` has changed after re-enumeration.

---

#### Step 6 — Flash the System Manager (SM) Image

Back in WSL, run:

```bash
python usb_boot_tool.py --op run-sm --sm <path_to_sysmgr.subimg>
```

**Example:**

```bash
python usb_boot_tool.py --op run-sm --sm default_images/default_sysmgr.subimg
```

**Expected output:**
```
Waiting for SM CDC to enumerate...
SM CDC detected - uploading/flashing SM...
SM flash complete!
[SM Flashing] SUCCESS!
```

---

#### Step 7 — Bind & Attach the SM CDC

Once SM is running, the device enumerates as `0xCAFE:0x4002`. Run `usbipd list` to find the new `BUSID`, then:

```powershell
# In Admin Windows Terminal
usbipd bind --busid <new_bus_id> --force

# In second Windows Terminal
usbipd attach --wsl --busid <new_bus_id>
```

---

#### Step 8 — Flash eMMC

```bash
python usb_boot_tool.py --op emmc --img-dir <path_to_eMMC_image_directory>
```

**Example:**

```bash
python usb_boot_tool.py --op emmc --img-dir /home/user/images/eMMCimg/
```

---

### 8.5 Quick Reference — Command Sequence

```powershell
# [Admin Windows Terminal]
usbipd list                              # Find BUSID for 06CB:019E
usbipd bind --busid <bus_id> --force

# [Second Windows Terminal]
usbipd attach --wsl --busid <bus_id>
```

```bash
# [WSL Terminal] — from Image_flashing/SL2610/
python usb_boot_tool.py --op run-spk
```

```powershell
# [Admin Windows Terminal] — after SPK flash (device re-enumerates)
usbipd bind --busid <bus_id> --force

# [Second Windows Terminal]
usbipd attach --wsl --busid <bus_id>
```

```bash
# [WSL Terminal]
python usb_boot_tool.py --op run-sm --sm <path_to_sysmgr.subimg>
```

```powershell
# [Admin Windows Terminal] — after SM flash (device now 0xCAFE:0x4002)
usbipd list                              # Find new BUSID
usbipd bind --busid <new_bus_id> --force

# [Second Windows Terminal]
usbipd attach --wsl --busid <new_bus_id>
```

```bash
# [WSL Terminal]
python usb_boot_tool.py --op emmc --img-dir <path_to_eMMC_image_directory>
```

---

### 8.6 Important Notes

- All `usbipd bind` commands **must be run in a Windows Terminal with Administrator privileges**.
- `usbipd attach` does **not** require admin and can be run in a regular Windows Terminal.
- After flashing is complete, **unbind the USB ports** to restore normal Windows usage:
  ```powershell
  usbipd unbind --busid <bus_id>
  ```