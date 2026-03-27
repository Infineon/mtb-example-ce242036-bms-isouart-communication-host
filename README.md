# PSOC&trade; 4 HV: PACSS I-V-T result transmission using iso UART (host)

This code example demonstrates reading current, voltage, and temperature measurements from an iso UART node device via the iso UART the multi-read command in **raw mode**, and converting the raw ADC counts into physical values on the host (master) side.

As an example of a battery management system (BMS) use case, the host device performs the following:
- Sends a wake-up sequence to bring up nodes, followed by node enumeration
- Configures the multi-read parameters (number of addresses to read per base address A and B)
- Periodically issues a multi-read command to retrieve six 16-bit data frames from the node (three 32-bit ADC results for current, voltage, and external temperature)
- Converts raw ADC counts to physical values (current (mA), voltage (V), temperature (&deg;C))
- Prints the results to a UART terminal every 500 ms intervals

[View this README on GitHub.](https://github.com/Infineon/mtb-example-ce242036-bms-isouart-communication-host)

[Provide feedback on this code example.](https://yourvoice.infineon.com/jfe/form/SV_1NTns53sK2yiljn?Q_EED=eyJVbmlxdWUgRG9jIElkIjoiQ0UyNDIwMzYiLCJTcGVjIE51bWJlciI6IjAwMi00MjAzNiIsIkRvYyBUaXRsZSI6IlBTT0MmdHJhZGU7IDQgSFY6IFBBQ1NTIEktVi1UIHJlc3VsdCB0cmFuc21pc3Npb24gdXNpbmcgaXNvIFVBUlQgKGhvc3QpIiwicmlkIjoic29yYS5zYXRvQGluZmluZW9uLmNvbSIsIkRvYyB2ZXJzaW9uIjoiMS4wLjAiLCJEb2MgTGFuZ3VhZ2UiOiJFbmdsaXNoIiwiRG9jIERpdmlzaW9uIjoiTUNEIiwiRG9jIEJVIjoiQVVUTyIsIkRvYyBGYW1pbHkiOiJBVVRPIFBTT0MifQ==)


## Requirements

- [ModusToolbox&trade;](https://www.infineon.com/modustoolbox) v3.7 or later (tested with v3.7)
- Board support package (BSP) minimum required version: 3.1.0
- Programming language: C
- Associated parts: [PSOC&trade; 4 HV MCU](https://www.infineon.com/products/microcontroller/32-bit-psoc-arm-cortex/psoc-4-hv-m0)


## Supported toolchains (make variable 'TOOLCHAIN')

- GNU Arm&reg; Embedded Compiler v14.2.1 (`GCC_ARM`) – Default value of `TOOLCHAIN`
- Arm&reg; Compiler v6.22 (`ARM`)
- IAR C/C++ Compiler v9.50.2 (`IAR`)


## Supported kits (make variable 'TARGET')

- [PSOC&trade; 4 HVPA-SPM 1.0 Evaluation Kit](https://www.infineon.com/cms/en/design-support/finder-selection-tools/product-finder/evaluation-board) (`KIT_PSOC-HVPA-SPM1_LITE`) – Default value of `TARGET`


## Hardware setup

This code example requires two boards connected via the iso UART interface: one programmed as the **host** (this example) and the other as the **node**.

Program the [PACSS I-V-T result transmission using iso UART (node)](https://github.com/Infineon/mtb-example-ce241948-bms-isouart-communication-node) companion node example on the node board.

Connect the iso UART differential signal lines (IFL/IFH) between the host and node boards using the iso UART-dedicated jumper included in the kit. The default topology is **Master-On-Top (MOT)**, where the host's Low interface connects to the node's High interface.

Set the jumper J6 on the KIT_PSOC-HVPA-SPM1_LITE node board to select the temperature sensor input to thermistor or potentiometer.

> **Note:** Some of the PSOC&trade; 4 HV kits ship with KitProg2 installed. ModusToolbox&trade; requires KitProg3. Before using this code example, make sure that the board is upgraded to KitProg3. The tool and instructions are available in the [Firmware Loader](https://github.com/Infineon/Firmware-loader) GitHub repository. If you do not upgrade, you will see an error like "unable to find CMSIS-DAP device" or "KitProg firmware is out of date".


## Software setup

See the [ModusToolbox&trade; tools package installation guide](https://www.infineon.com/ModusToolboxInstallguide) for information about installing and configuring the tools package.

Install a terminal emulator if you do not have one. Instructions in this document use [Tera Term](https://teratermproject.github.io/index-en.html).

This example requires no additional software or tools.


## Using the code example


### Create the project

The ModusToolbox&trade; tools package provides the Project Creator as both a GUI tool and a command line tool.

<details><summary><b>Use Project Creator GUI</b></summary>

1. Open the Project Creator GUI tool

   There are several ways to do this, including launching it from the dashboard or from inside the Eclipse IDE. For more details, see the [Project Creator user guide](https://www.infineon.com/ModusToolboxProjectCreator) (locally available at *{ModusToolbox&trade; install directory}/tools_{version}/project-creator/docs/project-creator.pdf*)

2. On the **Choose Board Support Package (BSP)** page, select a kit supported by this code example. See [Supported kits](#supported-kits-make-variable-target)

   > **Note:** To use this code example for a kit not listed here, you may need to update the source files. If the kit does not have the required resources, the application may not work

3. On the **Select Application** page:

   a. Select the **Applications(s) Root Path** and the **Target IDE**

      > **Note:** Depending on how you open the Project Creator tool, these fields may be pre-selected for you

   b. Select this code example from the list by enabling its check box

      > **Note:** You can narrow the list of displayed examples by typing in the filter box

   c. (Optional) Change the suggested **New Application Name** and **New BSP Name**

   d. Click **Create** to complete the application creation process

</details>


<details><summary><b>Use Project Creator CLI</b></summary>

The 'project-creator-cli' tool can be used to create applications from a CLI terminal or from within batch files or shell scripts. This tool is available in the *{ModusToolbox&trade; install directory}/tools_{version}/project-creator/* directory.

Use a CLI terminal to invoke the 'project-creator-cli' tool. On Windows, use the command-line 'modus-shell' program provided in the ModusToolbox&trade; installation instead of a standard Windows command-line application. This shell provides access to all ModusToolbox&trade; tools. You can access it by typing "modus-shell" in the search box in the Windows menu. In Linux and macOS, you can use any terminal application.

The following example clones the "[PACSS I-V-T result transmission using iso UART (host)](https://github.com/Infineon/mtb-example-ce242036-bms-isouart-communication-host)" application with the desired name "PACSS_I_V_T_result_transmission_using_iso_UART_host" configured for the *KIT_PSOC-HVPA-SPM1_LITE* BSP into the specified working directory, *C:/mtb_projects*:

   ```
   project-creator-cli --board-id KIT_PSOC-HVPA-SPM1_LITE --app-id mtb-example-ce242036-bms-isouart-communication-host --user-app-name PACSS_I_V_T_result_transmission_using_iso_UART_host --target-dir "C:/mtb_projects"
   ```

The 'project-creator-cli' tool has the following arguments:

Argument | Description | Required/optional
---------|-------------|-----------
`--board-id` | Defined in the <id> field of the [BSP](https://github.com/Infineon?q=bsp-manifest&type=&language=&sort=) manifest | Required
`--app-id`   | Defined in the <id> field of the [CE](https://github.com/Infineon?q=ce-manifest&type=&language=&sort=) manifest | Required
`--target-dir`| Specify the directory in which the application is to be created if you prefer not to use the default current working directory | Optional
`--user-app-name`| Specify the name of the application if you prefer to have a name other than the example's default name | Optional

<br>

> **Note:** The project-creator-cli tool uses the `git clone` and `make getlibs` commands to fetch the repository and import the required libraries. For details, see the "Project creator tools" section of the [ModusToolbox&trade; tools package user guide](https://www.infineon.com/ModusToolboxUserGuide) (locally available at {ModusToolbox&trade; install directory}/docs_{version}/mtb_user_guide.pdf).

</details>


### Open the project

After the project has been created, you can open it in your preferred development environment.


<details><summary><b>Eclipse IDE</b></summary>

If you opened the Project Creator tool from the included Eclipse IDE, the project will open in Eclipse automatically.

For more details, see the [Eclipse IDE for ModusToolbox&trade; user guide](https://www.infineon.com/MTBEclipseIDEUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_ide_user_guide.pdf*).

</details>


<details><summary><b>Visual Studio (VS) Code</b></summary>

Launch VS Code manually, and then open the generated *{project-name}.code-workspace* file located in the project directory.

For more details, see the [Visual Studio Code for ModusToolbox&trade; user guide](https://www.infineon.com/MTBVSCodeUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_vscode_user_guide.pdf*).

</details>


<details><summary><b>Arm&reg; Keil&reg; µVision&reg;</b></summary>

Double-click the generated *{project-name}.cprj* file to launch the Keil&reg; µVision&reg; IDE.

For more details, see the [Arm&reg; Keil&reg; µVision&reg; for ModusToolbox&trade; user guide](https://www.infineon.com/MTBuVisionUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_uvision_user_guide.pdf*).

</details>


<details><summary><b>IAR Embedded Workbench</b></summary>

Open IAR Embedded Workbench manually, and create a new project. Then select the generated *{project-name}.ipcf* file located in the project directory.

For more details, see the [IAR Embedded Workbench for ModusToolbox&trade; user guide](https://www.infineon.com/MTBIARUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mt_iar_user_guide.pdf*).

</details>


<details><summary><b>Command line</b></summary>

If you prefer to use the CLI, open the appropriate terminal, and navigate to the project directory. On Windows, use the command-line 'modus-shell' program; on Linux and macOS, you can use any terminal application. From there, you can run various `make` commands.

For more details, see the [ModusToolbox&trade; tools package user guide](https://www.infineon.com/ModusToolboxUserGuide) (locally available at *{ModusToolbox&trade; install directory}/docs_{version}/mtb_user_guide.pdf*).

</details>


## Operation

1. Connect both boards to your PC using the provided USB cables through their respective KitProg3 USB connectors

2. Connect the iso UART differential signal lines between the host and node boards using the iso UART jumper cable included in the kit

3. Program the node board with the [PACSS I-V-T result transmission using iso UART (node)](https://github.com/Infineon/mtb-example-ce241948-bms-isouart-communication-node) code example

4. Open a terminal program and select the KitProg3 COM port for the host board. Set the serial port parameters to 8N1 and 115200 baud

5. Program the host board (this example) using one of the following:

   <details><summary><b>Using Eclipse IDE</b></summary>

      1. Select the application project in the Project Explorer

      2. In the **Quick Panel**, scroll down, and click **\<Application Name> Program (KitProg3_MiniProg4)**
   </details>


   <details><summary><b>In other IDEs</b></summary>

   Follow the instructions in your preferred IDE.
   </details>


   <details><summary><b>Using CLI</b></summary>

     From the terminal, execute the `make program` command to build and program the application using the default toolchain to the default target. The default toolchain is specified in the application's Makefile but you can override this value manually:
      ```
      make program TOOLCHAIN=<toolchain>
      ```

      Example:
      ```
      make program TOOLCHAIN=GCC_ARM
      ```
   </details>

6. After programming, the host application starts automatically and performs the wake-up, enumeration, and multi-read configuration operations

7. Confirm that the terminal output displays measured current, voltage, and temperature values, refreshing every 500 ms intervals:

   ```
   Current value    : 0.12 [mA]
   Voltage value    : 3.3 [V]
   External Temp    : 25.1 [degree]
   ```

8. On the node board, rotate the potentiometer to change the current and voltage input

    **Figure 1. ADC results in terminal emulator**

    ![](images/adc_monitoring.png)


## Debugging

You can debug the example to step through the code.


<details><summary><b>In Eclipse IDE</b></summary>

Use the **\<Application Name> Debug (KitProg3_MiniProg4)** configuration in the **Quick Panel**. For details, see the "Program and debug" section in the [Eclipse IDE for ModusToolbox&trade; user guide](https://www.infineon.com/MTBEclipseIDEUserGuide).

</details>


<details><summary><b>In other IDEs</b></summary>

Follow the instructions in your preferred IDE.

</details>


## Design and implementation

### Overview

This code example implements the iso UART host (master) side for a BMS measurement. The host reads PACSS ADC results (current, voltage, and external temperature) from a connected iso UART node device using the **multi-read** command in **raw mode**, converts the raw counts into physical values, and outputs them via SCB UART.


### Features
- iso UART host operation with multi-read command for efficient bulk data retrieval
- Raw mode reception: The complete frame (node ID, address, data, CRC) is stored in the host SRAM for end-to-end integrity verification
- Conversion of raw 32-bit ADC counts to physical values:
  - Shunt current (mA)
  - High voltage (V)
  - External temperature (&deg;C)
- UART terminal output for measurement monitoring

**Figure 2. Software flowchart**

![](images/sw_flowchart.png)


### iso UART host initialization

The iso UART host initialization is implemented with the configuration in the `cybsp_init()` API in the *main.c* file for this code example to initialize the peripherals and clock dividers with the default configuration values in the Device Configurator.

**Table 1. iso UART host configuration parameters**

Parameter     | Value                            | Description
:------------ | :------------------------------- | :-----------------------------------------------------------------------------
Topology      | `CY_ISOUART_MOT` (Master-On-Top) | Host at top of chain, communicates via the Low interface
Receiver mode | `CY_ISOUART_RECEIVER_MODE_RAW`   | Entire frame (ID, address, data, CRC) is stored in SRAM (3 rows per frame)
Bit rate      | `CY_ISOUART_HOST_BITRATE_2_1MBPS`| 2.1 Mbps data rate
CRC policy    | `CY_ISOUART_CRC8_SAE_J1850`      | CRC-8 polynomial per SAE J1850
Block ID      | Enabled                          | Block ID addressing is used in command frames
Base address A | 32 (0x20)                       | Starting SRAM address for multi-read region A (ADC data)
Base address B | 64 (0x40)                       | Starting SRAM address for multi-read region B (reserved)


### SRAM allocation

After `cybsp_init()`, the host allocates local SRAM space for receiving multi-read reply frames using `Cy_ISOUART_HostSetSramSize()`. In raw mode, each frame occupies three SRAM rows (address+ID, data, CRC). The total SRAM allocation is:

```
SRAM size = (NUM_OF_ADDR_A + NUM_OF_ADDR_B) x 3 = (6 + 1) x 3 = 21 rows
```


### Wake-up sequence

Before the first command, the host enables a one-shot wake-up sequence using `Cy_ISOUART_HostEnableWakeSequence()`. The wake delay (`WAKEUP_DELAY_COUNT` = 0x2EE0 = 12000 cycles at 24 MHz HFCLK &asymp; 500 &micro;s) allows the node iso UART PHY to initialize and become ready to receive commands. The wake-up sequence is automatically prepended to the first command frame only.


### Node enumeration

Before communicating with nodes, the host must assign each node a unique ID. This is implemented by writing to the reserved CONFIG address (`CY_ISOUART_ADDR_CONFIG` = `0x36`):

1. The host forms a 16-bit configuration word containing the **node ID** (bits [5:0]), **block ID** (bits [8:6]), and **final-node flag** (bit [11])
2. A write command is sent with `nodeId = 0` (enumeration ID) to address `CY_ISOUART_ADDR_CONFIG`
3. The host reads back the configuration from the newly assigned node ID and verifies that the node ID, block ID, and final-node flag match the intended values

> **Note:** The bit layout of the configuration word (shift values for block ID and final-node flag) depends on the node device. For the PSOC&trade; 4 HVPA SPM 1.0 device, the block ID starts at bit 6 and the final-node flag is at bit 11. See the device reference manual for details.


### Multi-read configurations

The host configures the multi-read parameters by writing to the reserved multi-read configuration address (`CY_ISOUART_ADDR_MULTI_READ_CFG` = `0x32`) using a broadcast command (node ID 63):

**Table 2. Multi-read configuration**

Field                | Value | Description
:------------------- | :---- | :------------------------------------------------------
A read num           | 6     | Read 6 consecutive addresses from base address A
A subtract           | 0     | Output the register value as-is (no subtraction)
B read num           | 1     | Read 1 address from base address B
B subtract           | 0     | Output the register value as-is (no subtraction)

With this configuration, a single multi-read command (`CY_ISOUART_ADDR_MULTI_READ` = `0x31`) retrieves 7 frames in one transaction: 6 frames from base address A (ADC data) and 1 frame from base address B.


### Main loop: Multi-read and data conversion

The main loop repeats every 500 ms (`LOOP_INTERVAL_MS`) and performs:

1. **Multi-read command:** `Cy_ISOUART_HostSendReadCommand()` sends a single read command to the multi-read address (`CY_ISOUART_ADDR_MULTI_READ`). The node's iso UART hardware automatically responds with all configured frames
2. **SRAM read:** A loop reads the raw frames from the host's local SRAM into `adcDataFrame[NUM_OF_ADDR_A]` (base address A) using `Cy_ISOUART_HostReadSramRaw()`
3. **Data reconstruction:** Each 32-bit ADC result is reconstructed from two consecutive 16-bit frames (LSB and MSB):
4. **Physical value conversion:** Raw counts are converted using the formulas:
   - **Current:** `rawCount x VREFH x 1000 / (MAX_COUNT x ANALOG_GAIN) / SHUNT_RESISTANCE` &rarr; mA
   - **Voltage:** `rawCount x VREFH / (MAX_COUNT x ANALOG_GAIN) x HVDIV_ATTENUATION` &rarr; V
   - **Temperature:** `rawCount x VTS_REF / (MAX_COUNT x ANALOG_GAIN)` &rarr; voltage, then an 8th-order polynomial converts the NTC thermistor voltage to &deg;C
5. **Terminal output:** The converted values are printed via SCB UART

### Command completion polling

All iso UART communication uses polling (interrupts are disabled via `Cy_ISOUART_SetInterruptMask(ISOUART_HOST_HW, 0)`). Two separate polling functions are provided:

- **`WaitForWriteCompletion()`:** Used after write commands:
  1. Waits for `CY_ISOUART_INTR_WRITE_COMPLETE`, confirms that the host has finished sending the command frame
  2. Waits for `CY_ISOUART_INTR_MASTER_LOW_FRAME_RECEIVED`, confirms that the node reply has been received
  3. Implements a timeout (`REPLYs_TIMEOUT_MS` = 100 ms) to avoid blocking indefinitely if no node replies

- **`WaitForReadCompletion()`:** Used after read/multi-read commands:
  1. Waits for `CY_ISOUART_INTR_WRITE_COMPLETE`, confirms that the host has finished sending the command frame
  2. Waits for `CY_ISOUART_INTR_MASTER_LOW_SRAM_FULL` or `CY_ISOUART_INTR_MASTER_HIGH_SRAM_FULL`, confirms that the read data has been stored in SRAM
  3. Implements a timeout (`REPLY_TIMEOUT_MS` = 100 ms) to avoid blocking indefinitely if no node replies


### Interface side and topology

The iso UART host has two physical interfaces: **Low** and **High**. The interface used for communication depends on the chain topology.

**Table 3. Interface side and topology**

Topology | Interface used for node replies | Description
:------- | :------------------------------ | :-------------------------------------
MOT      | Low                             | Master-On-Top, chain extends downward
MOB      | High                            | Master-On-Bottom, chain extends upward
MOT_RING | Low (+ High for loopback)       | Master-On-Top with ring return path
MOB_RING | High (+ Low for loopback)       | Master-On-Bottom with ring return path

<br>

This example uses `CY_ISOUART_IF_LOW` for the default MOT topology. When using a different topology, change the interface side argument passed to `Cy_ISOUART_HostReadSramRaw()` accordingly.


### Raw mode frame layout

In raw mode, the host stores the entire received frame in SRAM, using three rows per frame.

**Table 4. SRAM row in raw mode**

SRAM row      | Content
:------------ | :--------------------------------------------------------------
Row N         | Address (bits [7:0]), Node ID (bits [15:8])
Row N+1       | Data (bits [15:0])
Row N+2       | CRC (bits [7:0])

The `Cy_ISOUART_HostReadSramRaw()` API reads these three rows and populates a `cy_stc_isouart_raw_frame_t` structure with the `addr`, `nodeId`, `data`, and `crc` fields. The iso UART hardware automatically verifies CRC on received frames and sets `CY_ISOUART_INTR_MASTER_CRC_ERROR` if a mismatch is detected.


### Node SRAM address map (expected by this host)

The host expects the node to store ADC results at the following SRAM addresses, starting from base address A (0x20):

**Table 5. Node SRAM address map**

16-bit row      | Address | Description
:-------------- | :------ | :---------------------------------------------
Current LSB     | 0x20    | Lower 16 bits of 32-bit current ADC result
Current MSB     | 0x21    | Upper 16 bits of 32-bit current ADC result
Voltage LSB     | 0x22    | Lower 16 bits of 32-bit voltage ADC result
Voltage MSB     | 0x23    | Upper 16 bits of 32-bit voltage ADC result
Temperature LSB | 0x24    | Lower 16 bits of 32-bit temperature ADC result
Temperature MSB | 0x25    | Upper 16 bits of 32-bit temperature ADC result

<br>


### ADC conversion parameters

The host uses compile-time constants for `MAX_COUNT` and `ANALOG_GAIN` that must match the node's PACSS DCHAN configuration. These values determine the full-scale range of the ADC and are essential for correct physical-value conversion:

**Table 6. ADC conversion parameters**

Parameter              | DCHAN0 (current) | DCHAN1 (voltage) | DCHAN2 (temperature)
:--------------------- | :---------------- | :--------------- | :-------------------
MAX_COUNT              | 1,207,959,552     | 301,989,888      | 1,048,576
ANALOG_GAIN            | 0.5               | 1.0              | 1.0
Reference voltage      | VREFH (1.2 V)     | VREFH (1.2 V)    | VTS_REF (1.1 V)

<br>

> **Note:** In this code example, the `MAX_COUNT` and `ANALOG_GAIN` values are defined as compile-time constants on the host side. In a production system, these values should be read from the node device at startup via iso UART and verified to match the host-side macros. For details on these parameters, refer to the Architecture Reference Manual and the companion node code example.


### Limitations

- **Data atomicity**: The node firmware updates each ADC result independently (current, voltage, and temperature are measured at different rates). If the host issues a multi-read command while the node is updating an ADC result in SRAM, it is possible to read a partially updated 32-bit value (e.g., new LSB with old MSB). In practice, the update window is only a few microseconds, making this unlikely at the 500 ms polling interval. For production systems, consider implementing an application-level integrity mechanism such as an alive counter or sequence counter in a dedicated SRAM address


### Resources and settings

**Table 7. Application resources**

Resource   | Alias/object   | Purpose
:--------- | :------------- | :-------------------------------------------------------------------
ISOUART    | ISOUART_HOST   | iso UART peripheral configured in host mode (raw mode, multi-read)
UART (SCB) | UART           | SCB UART used for debug output to a terminal emulator

<br>


## Related resources

Resources  | Links
-----------|----------------------------------
Application notes  | [AN230264](https://documentation.infineon.com/psoc4atv/docs/ygz1669348171791) – Getting started with PSOC&trade; HVPA family <br> [AN0034](https://www.infineon.com/row/public/documents/10/42/infineon-an0034-getting-started-with-psoc-4-hv-ms-mcus-in-modustoolbox-applicationnotes-en.pdf) – Getting started with PSOC&trade; 4 HVMS and PSOC&trade; 4 HVPA MCUs in ModusToolbox&trade;
Code examples  | [Using ModusToolbox&trade;](https://github.com/Infineon/Code-Examples-for-ModusToolbox-Software) on GitHub
Device documentation | [PSOC&trade; 4 HVPA MCU reference manuals](https://documentation.infineon.com/psoc4atv/docs/vkg1670389100008) <br>[PSOC&trade; 4 HVPA datasheets](https://documentation.infineon.com/psoc4atv/docs/rsd1669346756301)
Development kits | Select your kits from the [Evaluation board finder](https://www.infineon.com/cms/en/design-support/finder-selection-tools/product-finder/evaluation-board)
Libraries on GitHub | [mtb-pdl-cat2](https://github.com/Infineon/mtb-pdl-cat2) – PSOC&trade; 4 Peripheral Driver Library (PDL)<br> [mtb-hal-cat2](https://github.com/Infineon/mtb-hal-cat2) – Hardware Abstraction Layer (HAL) library
Tools  | [ModusToolbox&trade;](https://www.infineon.com/modustoolbox) – ModusToolbox&trade; software is a collection of easy-to-use libraries and tools enabling rapid development with Infineon MCUs for applications ranging from wireless and cloud-connected systems, edge AI/ML, embedded sense and control, to wired USB connectivity using PSOC&trade; Industrial/IoT MCUs, AIROC&trade; Wi-Fi and Bluetooth&reg; connectivity devices, XMC&trade; Industrial MCUs, and EZ-USB&trade;/EZ-PD&trade; wired connectivity controllers. ModusToolbox&trade; incorporates a comprehensive set of BSPs, HAL, libraries, configuration tools, and provides support for industry-standard IDEs to fast-track your embedded application development.

<br>


## Other resources

Infineon provides a wealth of data at [www.infineon.com](https://www.infineon.com) to help you select the right device, and quickly and effectively integrate it into your design.


## Document history

Document title: *CE242036* - *PSOC&trade; 4 HV: PACSS I-V-T result transmission using iso UART (host)*

 Version | Description of change
 ------- | ---------------------
 1.0.0   | New code example
<br>


All referenced product or service names and trademarks are the property of their respective owners.

The Bluetooth&reg; word mark and logos are registered trademarks owned by Bluetooth SIG, Inc., and any use of such marks by Infineon is under license.

PSOC&trade;, formerly known as PSoC&trade;, is a trademark of Infineon Technologies. Any references to PSoC&trade; in this document or others shall be deemed to refer to PSOC&trade;.

---------------------------------------------------------

(c) 2026, Infineon Technologies AG, or an affiliate of Infineon Technologies AG. All rights reserved.
This software, associated documentation and materials ("Software") is owned by Infineon Technologies AG or one of its affiliates ("Infineon") and is protected by and subject to worldwide patent protection, worldwide copyright laws, and international treaty provisions. Therefore, you may use this Software only as provided in the license agreement accompanying the software package from which you obtained this Software. If no license agreement applies, then any use, reproduction, modification, translation, or compilation of this Software is prohibited without the express written permission of Infineon.
<br>
Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A SPECIFIC USE/PURPOSE OR MERCHANTABILITY. Infineon reserves the right to make changes to the Software without notice. You are responsible for properly designing, programming, and testing the functionality and safety of your intended application of the Software, as well as complying with any legal requirements related to its use. Infineon does not guarantee that the Software will be free from intrusion, data theft or loss, or other breaches (“Security Breaches”), and Infineon shall have no liability arising out of any Security Breaches. Unless otherwise explicitly approved by Infineon, the Software may not be used in any application where a failure of the Product or any consequences of the use thereof can reasonably be expected to result in personal injury.
