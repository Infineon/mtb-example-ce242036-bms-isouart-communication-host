/******************************************************************************
 * File Name: main.c
 *
 * Description: Host side of PACSS I-V-T result transmission using iso UART.
 *              Reads current, voltage, and temperature ADC results from a
 *              iso UART node via multi-read command in raw mode, converts
 *              raw counts to physical values, and outputs them via SCB UART.
 *
 * Related Document: See README.md
 *
 ******************************************************************************
 * (c) 2026, Infineon Technologies AG, or an affiliate of Infineon
 * Technologies AG. All rights reserved.
 * This software, associated documentation and materials ("Software") is
 * owned by Infineon Technologies AG or one of its affiliates ("Infineon")
 * and is protected by and subject to worldwide patent protection, worldwide
 * copyright laws, and international treaty provisions. Therefore, you may use
 * this Software only as provided in the license agreement accompanying the
 * software package from which you obtained this Software. If no license
 * agreement applies, then any use, reproduction, modification, translation, or
 * compilation of this Software is prohibited without the express written
 * permission of Infineon.
 *
 * Disclaimer: UNLESS OTHERWISE EXPRESSLY AGREED WITH INFINEON, THIS SOFTWARE
 * IS PROVIDED AS-IS, WITH NO WARRANTY OF ANY KIND, EXPRESS OR IMPLIED,
 * INCLUDING, BUT NOT LIMITED TO, ALL WARRANTIES OF NON-INFRINGEMENT OF
 * THIRD-PARTY RIGHTS AND IMPLIED WARRANTIES SUCH AS WARRANTIES OF FITNESS FOR A
 * SPECIFIC USE/PURPOSE OR MERCHANTABILITY.
 * Infineon reserves the right to make changes to the Software without notice.
 * You are responsible for properly designing, programming, and testing the
 * functionality and safety of your intended application of the Software, as
 * well as complying with any legal requirements related to its use. Infineon
 * does not guarantee that the Software will be free from intrusion, data theft
 * or loss, or other breaches ("Security Breaches"), and Infineon shall have
 * no liability arising out of any Security Breaches. Unless otherwise
 * explicitly approved by Infineon, the Software may not be used in any
 * application where a failure of the Product or any consequences of the use
 * thereof can reasonably be expected to result in personal injury.
 *****************************************************************************/

/******************************************************************************
 * Include header files
 *****************************************************************************/
#include "cy_pdl.h"
#include "cybsp.h"
#include "cy_retarget_io.h"
#include <stdio.h>
#include <math.h>

/******************************************************************************
 * Macros
 *****************************************************************************/
/* VREFH is HPBGR = 1.2 [V] */
#define VREFH_VOLTAGE (1.2F)

/* Shunt resistance on the evaluation kit is 4.02 [Ohm] */
#define SHUNT_RESISTANCE (4.02F)

/* Used for converting attenuated voltage back to voltage between pins. */
/* Calculated with the condition in potentiometer is on its highest resistor
 * value point and the highest value is 250 [kohm] for the evaluation kit.
 * VSENSE inputs potential between 910 [kohm] resistor and potentiometer.
 * (910 + 250) / 250 = 4.64
 */
#define HVDIV_ATTENUATION_MV (4.64F)

/* VTS_REF is (VTS_SUP - VTS_RET)/3 = VDDA/3 = 1.1 [V], divided in PACSS RefSys */
#define VTS_REF_VOLTAGE (1.1F)

/* Volts to millivolts */
#define V_TO_MV (1000u)

/* MAX_COUNT and ANALOG_GAIN are introduced by each PACSS DCHAN config of node device.
 * Those values are defined as designed Compile-time constants.
 * Please read those values from node device at startup via iso UART
 * and verify that they match the macro values on the host side.
 * For more details about the definition of MAX_COUNT and ANALOG_GAIN, please refer to
 * Architecture reference manual.
 * For more details about the node configuration, please refer to node code example
 * mtb-example-ce241948-bms-isouart-communication-node.
 */
/* Possible maximum counts of raw data*/
#define MAX_COUNT_NODE_DCHAN0 (1207959552u)
#define MAX_COUNT_NODE_DCHAN1 (301989888u)
#define MAX_COUNT_NODE_DCHAN2 (1048576u)

/* Analog gain representing the product of the gain of the programmable gain amplifier
 * and the gain produced by the modulator's capacitor array
 */
#define ANALOG_GAIN_NODE_DCHAN0 (0.5F)
#define ANALOG_GAIN_NODE_DCHAN1 (1.0F)
#define ANALOG_GAIN_NODE_DCHAN2 (1.0F)

/* 25 degrees Celsius as room temperature represented in 12.20 fixed point */
#define ROOM_TEMPERATURE (0x01900000)

#define BASE_ADDR_A (32u)
#define BASE_ADDR_B (64u)

/* Timeout duration [ms] to wait for node reply after host transmission completes */
#define REPLY_TIMEOUT_MS (100u)

/* Wakeup delay count for 500us at 24MHz HFCLK (0x2EE0 = 12000 cycles) */
#define WAKEUP_DELAY_COUNT (0x2EE0u)

/* Delay [ms] after receiving a frame before next operation */
#define POST_FRAME_DELAY_MS (10u)

/* Main loop interval [ms] */
#define LOOP_INTERVAL_MS (500u)

#define LED_ON (0xFFFFu)
#define LED_OFF (0x0000u)

#define NUM_OF_ADDR_A (6u)
#define NUM_OF_ADDR_B (1u)

#define FRAME_NUM_PER_ADDR (3u)

#define SUBTRACT_ONE_REG_OUTPUT (0u)
#define AS_IS_REG_OUTPUT (1u)

/* When using RECEIVE_MODE = RAW, each receive requires three addresses */
#define SRAM_FRAME_NUM_BASE_ADDR_A (NUM_OF_ADDR_A * FRAME_NUM_PER_ADDR)
#define SRAM_FRAME_NUM_BASE_ADDR_B (NUM_OF_ADDR_B * FRAME_NUM_PER_ADDR)

#define MIN_SRAM_SIZE (SRAM_FRAME_NUM_BASE_ADDR_A + SRAM_FRAME_NUM_BASE_ADDR_B)

/* For raw mode, three SRAM address rows are used for each frame and read data
 * is stored in SRAM address with offset 1. */
#define SRAM_ADDR (0u)
#define SRAM_DATA_PACKET (SRAM_ADDR + 1)

/* This example use only one node */
#define BLOCK_ID 0u
#define NODE_ID 1u
#define IS_FINAL_NODE true

/* Reserved ID for read command to read back iso UART interface register configuration */
#define ID_FOR_READ_CONFIG (0u)

/* Reserved ID for broadcast command */
#define ID_FOR_BC (63u)

/* Used to update ADC result on terminal screen */
const char clear_screen_sequence[] = "\x1B[2J\x1B[H";

/* Bit shift for most significant bits */
#define BIT_SHIFT_MSB (16u)

/******************************************************************************
 * Function Prototypes
 *****************************************************************************/
static void WaitForWriteCompletion(void);
static void WaitForReadCompletion(void);
static float32_t Calculate_Current_Result(int32_t rawCount);
static float32_t Calculate_Voltage_Result(int32_t rawCount);
static float32_t Calculate_Ex_Temp_Result(int32_t rawCount);

/******************************************************************************
 * Function Definitions
 *****************************************************************************/

/******************************************************************************
 * Function Name: main
 ******************************************************************************
 * Summary:
 *   1. Initializes the device and board peripherals.
 *   2. Enables the ISOUART and sends wakeup sequence.
 *   3. Enumerates the node in the chain (CONFIG command).
 *   4. Configures multi-read parameters.
 *   5. Continuously reads ADC data via multi-read, converts to physical
 *      values (current, voltage, temperature), and outputs via UART.
 *
 * Parameters:
 *  none
 *
 * Return:
 *  int
 *
 *****************************************************************************/
int main(void)
{
    cy_rslt_t result;
    cy_stc_scb_uart_context_t UART_context;
    cy_stc_isouart_raw_frame_t adcDataFrame[NUM_OF_ADDR_A];

    /* Initialize the device and board peripherals */
    result = cybsp_init();
    if (result != CY_RSLT_SUCCESS)
    {
        CY_ASSERT(0);
    }

    /* Enable global interrupts */
    __enable_irq();

    /* Initialize UART */
    Cy_SCB_UART_Init(UART_HW, &UART_config, &UART_context);
    Cy_SCB_UART_Enable(UART_HW);
    cy_retarget_io_init(UART_HW);

    /* Allocate SRAM for multi-read */
    Cy_ISOUART_HostSetSramSize(ISOUART_HOST_HW, MIN_SRAM_SIZE, 0u);

    /* Enable the ISOUART */
    Cy_ISOUART_Enable(ISOUART_HOST_HW);

    /* Do not use interrupts. Use polling instead */
    Cy_ISOUART_SetInterruptMask(ISOUART_HOST_HW, 0);

    /* For 1st command, need to enable wakeup sequence to awake nodes in the chain.
     * This request is oneshot, and no need to send the wakeup sequence other than 1st command.
     * The wakeup delay depends on nodes in the chain, the delay allows nodes to setup themselves to react commands.
     * For PSOC4 HVPA SPM 1.0 minimal 500us delay is enough.
     */
    Cy_ISOUART_HostEnableWakeSequence(ISOUART_HOST_HW, WAKEUP_DELAY_COUNT);

    /**************************************************************************
     * Enumerate nodes in the chain.
     * This example uses only one node, but this step is necessary to apply
     * node ID to the node and make the node ready for communication.
     *************************************************************************/
    {
        /* ISOUART_IF_CONFIG type:
         * Shift value varies based on the node device, please refer to the device TRM for details.
         * For PSOC4 HVPA SPM 1.0 as a node, the shift value is 6 for block ID, and 11 for final node.
         */
        const uint16_t configData = (NODE_ID | (BLOCK_ID << 6) | (IS_FINAL_NODE << 11));

        /* Issue CONFIG command into the bus.
         * Node ID in the enumeration command must be 0.
         * Prior to the command frame, requested wakeup sequence will be sent.
         */
        Cy_ISOUART_HostSendWriteCommand(ISOUART_HOST_HW, BLOCK_ID, ID_FOR_READ_CONFIG,
                                        CY_ISOUART_ADDR_CONFIG, configData);
        WaitForWriteCompletion();

        /* This is not mandatory, but for safety, applied node ID should be read back and verified */
        Cy_ISOUART_HostSendReadCommand(ISOUART_HOST_HW, BLOCK_ID, NODE_ID, CY_ISOUART_ADDR_CONFIG);
        while ((Cy_ISOUART_GetInterruptStatus(ISOUART_HOST_HW) & CY_ISOUART_INTR_MASTER_LOW_FRAME_RECEIVED) == 0u);
        Cy_ISOUART_ClearInterrupt(ISOUART_HOST_HW, CY_ISOUART_INTR_MASTER_LOW_FRAME_RECEIVED);

        const uint16_t readData = Cy_ISOUART_ReadSramRow16(ISOUART_HOST_HW, SRAM_DATA_PACKET);

        /* CONFIG command data bit layout (refer to device TRM for bit positions):
         * Bits [5:0]  = Node ID
         * Bits [8:6]  = Block ID
         * Bit  [11]   = Final Node flag
         */
        uint8_t readNodeId = (uint8_t)((readData >> 0) & 0x3F);
        uint8_t readBlockId = (uint8_t)((readData >> 6) & 0x7);
        bool readIsFinalNode = (bool)((readData >> 11) & 0x1);

        if ((NODE_ID != readNodeId) ||
            (BLOCK_ID != readBlockId) ||
            (IS_FINAL_NODE != readIsFinalNode))
        {
            /* Block ID, node ID, or final node flag mismatch */
            CY_ASSERT(0);
        }
    }

    /**************************************************************************
     * Configure multi-read parameters for nodes in the chain.
     * This step sets the number of addresses and subtract mode for
     * base address A and B used in multi-read operations.
     *************************************************************************/
    {
        /* Configure multi-read parameters */
        const uint16_t multiReadConfigData = ((NUM_OF_ADDR_A << CY_ISOUART_IF_MULTI_READ_CFG_A_READ_NUM_Pos) |
                                              (SUBTRACT_ONE_REG_OUTPUT << CY_ISOUART_IF_MULTI_READ_CFG_A_SUBTRACT_Pos) |
                                              (NUM_OF_ADDR_B << CY_ISOUART_IF_MULTI_READ_CFG_B_READ_NUM_Pos) |
                                              (SUBTRACT_ONE_REG_OUTPUT << CY_ISOUART_IF_MULTI_READ_CFG_B_SUBTRACT_Pos));
        Cy_ISOUART_HostSendWriteCommand(ISOUART_HOST_HW, BLOCK_ID, ID_FOR_BC,
                                        CY_ISOUART_ADDR_MULTI_READ_CFG, multiReadConfigData);
        WaitForWriteCompletion();
    }

    for (;;)
    {
        printf(clear_screen_sequence);

        /* Normally, needs to send WDG command cyclically to nodes to continue awaking nodes.
         * In this case, node feeds WDG by itself.
         */

        Cy_ISOUART_HostSendReadCommand(ISOUART_HOST_HW, BLOCK_ID, NODE_ID, CY_ISOUART_ADDR_MULTI_READ);
        WaitForReadCompletion();

        for (uint8_t i = 0; i < NUM_OF_ADDR_A; i++)
        {
            Cy_ISOUART_HostReadSramRaw(ISOUART_HOST_HW, CY_ISOUART_IF_LOW, i, &adcDataFrame[i]);
        }

        /* Reconstruct 32-bit raw result for current, voltage and external temperature measurement */
        int32_t rawResultCurrent = (int32_t)(adcDataFrame[0].data | (adcDataFrame[1].data << BIT_SHIFT_MSB));
        int32_t rawResultVoltage = (int32_t)(adcDataFrame[2].data | (adcDataFrame[3].data << BIT_SHIFT_MSB));
        int32_t rawResultExtTemp = (int32_t)(adcDataFrame[4].data | (adcDataFrame[5].data << BIT_SHIFT_MSB));

        float32_t currentResult = Calculate_Current_Result(rawResultCurrent);
        float32_t voltageResult = Calculate_Voltage_Result(rawResultVoltage);
        float32_t extTempResult = Calculate_Ex_Temp_Result(rawResultExtTemp);

        printf("Current value    : %.2f [mA]\r\n", currentResult);
        printf("Voltage value    : %.1f [V]\r\n", voltageResult);
        printf("External Temp    : %.1f [degree]\r\n", extTempResult);

        Cy_SysLib_Delay(LOOP_INTERVAL_MS);
    }
}

/******************************************************************************
 * Function Name: WaitForWriteCompletion
 ******************************************************************************
 * Summary:
 *   Waits for write command completion by polling.
 *   Phase 1: Waits for WRITE_COMPLETE (host has finished sending the command frame).
 *   Phase 2: Waits for FRAME_RECEIVED (node reply) with timeout.
 *   Asserts on timeout if no node reply is received.
 *
 *   The receiving I/F side depends on the topology:
 *   - MOT      => received by LOW I/F
 *   - MOB      => received by HIGH I/F
 *   - MOT_RING => received by HIGH I/F
 *   - MOB_RING => received by LOW I/F
 *
 * Parameters:
 *  none
 *
 * Return:
 *  void
 *
 *****************************************************************************/
static void WaitForWriteCompletion(void)
{
    uint32_t intrStatus = 0u;

    /* Phase 1: Wait for WRITE_COMPLETE - host has finished sending the command frame */
    do
    {
        intrStatus = Cy_ISOUART_GetInterruptStatus(ISOUART_HOST_HW);
    } while ((intrStatus & CY_ISOUART_INTR_WRITE_COMPLETE) == 0u);

    Cy_ISOUART_ClearInterrupt(ISOUART_HOST_HW, CY_ISOUART_INTR_WRITE_COMPLETE);

    /* Phase 2: Wait for FRAME_RECEIVED (node reply) with timeout */
    for (uint32_t elapsed = 0u; elapsed < REPLY_TIMEOUT_MS; elapsed++)
    {
        intrStatus = Cy_ISOUART_GetInterruptStatus(ISOUART_HOST_HW);
        if ((intrStatus & CY_ISOUART_INTR_MASTER_LOW_FRAME_RECEIVED) != 0u)
        {
            Cy_ISOUART_ClearInterrupt(ISOUART_HOST_HW, CY_ISOUART_INTR_MASTER_LOW_FRAME_RECEIVED);
            Cy_SysLib_Delay(POST_FRAME_DELAY_MS);
            return;
        }
        Cy_SysLib_Delay(1u);
    }

    /* Timeout: No node reply received */
    CY_ASSERT(0);
}

/******************************************************************************
 * Function Name: WaitForReadCompletion
 ******************************************************************************
 * Summary:
 *   Waits for read command completion by polling.
 *   Phase 1: Waits for WRITE_COMPLETE (host has finished sending the command frame).
 *   Phase 2: Waits for SRAM_FULL (read data stored in SRAM) with timeout.
 *   Asserts on timeout if no node reply is received.
 *
 *   The receiving I/F side depends on the topology:
 *   - MOT      => received by LOW I/F
 *   - MOB      => received by HIGH I/F
 *   - MOT_RING => received by HIGH I/F
 *   - MOB_RING => received by LOW I/F
 *
 * Parameters:
 *  none
 *
 * Return:
 *  void
 *
 *****************************************************************************/
static void WaitForReadCompletion(void)
{
    uint32_t intrStatus = 0u;

    /* Phase 1: Wait for WRITE_COMPLETE - host has finished sending the command frame */
    do
    {
        intrStatus = Cy_ISOUART_GetInterruptStatus(ISOUART_HOST_HW);
    } while ((intrStatus & CY_ISOUART_INTR_WRITE_COMPLETE) == 0u);

    Cy_ISOUART_ClearInterrupt(ISOUART_HOST_HW, CY_ISOUART_INTR_WRITE_COMPLETE);

    /* Phase 2: Wait for SRAM_FULL (read data stored) with timeout */
    for (uint32_t elapsed = 0u; elapsed < REPLY_TIMEOUT_MS; elapsed++)
    {
        intrStatus = Cy_ISOUART_GetInterruptStatus(ISOUART_HOST_HW);
        if ((intrStatus & CY_ISOUART_INTR_MASTER_LOW_SRAM_FULL)  != 0u ||
            (intrStatus & CY_ISOUART_INTR_MASTER_HIGH_SRAM_FULL) != 0u)
        {
            Cy_ISOUART_ClearInterrupt(ISOUART_HOST_HW, CY_ISOUART_INTR_MASTER_LOW_SRAM_FULL |
                                                       CY_ISOUART_INTR_MASTER_HIGH_SRAM_FULL);
            Cy_SysLib_Delay(POST_FRAME_DELAY_MS);
            return;
        }
        Cy_SysLib_Delay(1u);
    }

    /* Timeout: No node reply received */
    CY_ASSERT(0);
}

/******************************************************************************
 * Function Name: Calculate_Current_Result
 ******************************************************************************
 * Summary:
 *   Converts raw ADC count from DCHAN0 to current in milliamps.
 *   Uses VREFH, MAX_COUNT, ANALOG_GAIN, and shunt resistance for conversion.
 *
 * Parameters:
 *  int32_t rawCount - Raw ADC count from node DCHAN0
 *
 * Return:
 *  float32_t - Current value in milliamps [mA]
 *
 *****************************************************************************/
static float32_t Calculate_Current_Result(int32_t rawCount)
{
    /* Convert to voltage used VREFH as a reference voltage */
    float32_t acquiredVoltage = (((float32_t)rawCount * VREFH_VOLTAGE * V_TO_MV) /
                                 ((float32_t)MAX_COUNT_NODE_DCHAN0 * ANALOG_GAIN_NODE_DCHAN0));

    /* Derivation of high voltage value of monitoring battery
     * It is pseudo value just for the evaluation unless potentiometer iss
     * on its highest resistor value point
     */
    float32_t current = acquiredVoltage / SHUNT_RESISTANCE;
    return current;
}

/******************************************************************************
 * Function Name: Calculate_Voltage_Result
 ******************************************************************************
 * Summary:
 *   Converts raw ADC count from DCHAN1 to voltage in volts.
 *   Uses VREFH, MAX_COUNT, ANALOG_GAIN, and HV divider attenuation
 *   for conversion.
 *
 * Parameters:
 *  int32_t rawCount - Raw ADC count from node DCHAN1
 *
 * Return:
 *  float32_t - Voltage value in volts [V]
 *
 *****************************************************************************/
static float32_t Calculate_Voltage_Result(int32_t rawCount)
{
    /* Convert to voltage as a reference voltage  */
    float32_t acquiredVoltage = (((float32_t)rawCount * VREFH_VOLTAGE) /
                                 ((float32_t)MAX_COUNT_NODE_DCHAN1 * ANALOG_GAIN_NODE_DCHAN1));

    /* Derivation of high voltage value of monitoring battery
     * It is pseudo value just for the evaluation unless potentiometer is
     * on its highest resistor value point
     */
    float32_t voltage = acquiredVoltage * HVDIV_ATTENUATION_MV;
    return voltage;
}

/******************************************************************************
 * Function Name: Calculate_Ex_Temp_Result
 ******************************************************************************
 * Summary:
 *   Converts raw ADC count from DCHAN2 to external temperature in degrees
 *   Celsius. Uses VTS_REF, MAX_COUNT, ANALOG_GAIN and a polynomial
 *   approximation formula for the NTC thermistor (NCU15XH103D6SRC).
 *
 * Parameters:
 *  int32_t rawCount - Raw ADC count from node DCHAN2
 *
 * Return:
 *  float32_t - Temperature value in degrees Celsius
 *
 *****************************************************************************/
static float32_t Calculate_Ex_Temp_Result(int32_t rawCount)
{
    /* Convert to millivolts */
    float32_t acquiredVoltage = (((float32_t)rawCount * VTS_REF_VOLTAGE) /
                                 ((float32_t)MAX_COUNT_NODE_DCHAN2 * ANALOG_GAIN_NODE_DCHAN2));

    /* Derivation of external temperature by substituting voltage
     * Use following formula supplied by SimSurfing of Murata Manufacturing Co., Ltd.
     * URL of SimSurfing https://go.murata.com/en-simntc-n
     * It is only for this circuit using NCU15XH103D6SRC.
     * x = voltage
     * 10319.957* x^8 - 51560.967* x^7 + 107676.62* x^6 - 122531.31* x^5 + 83019.201* x^4 - 34483.628* x^3 + 8789.8853* x^2 - 1434.7132* x + 178.41247
     */
    float32_t extTemp =   10319.957 * powf(acquiredVoltage, 8) \
                        - 51560.967 * powf(acquiredVoltage, 7) \
                        + 107676.62 * powf(acquiredVoltage, 6) \
                        - 122531.31 * powf(acquiredVoltage, 5) \
                        + 83019.201 * powf(acquiredVoltage, 4) \
                        - 34483.628 * powf(acquiredVoltage, 3) \
                        + 8789.8853 * powf(acquiredVoltage, 2) \
                        - 1434.7132 * powf(acquiredVoltage, 1) \
                        + 178.41247;
    return extTemp;
}

/* [] END OF FILE */
