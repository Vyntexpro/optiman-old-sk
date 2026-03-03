#ifndef HLW8032_BTS_H_
#define HLW8032_BTS_H_

#include "main.h"

#define HLW_DATA_SIZE   24
#define VP              2   // voltage parameter index in HLW registers data
#define V               5   // voltage index in HLW registers data
#define IP              8   // Current parameter index in HLW registers data
#define I               11  // Current index in HLW registers data
#define PP              14  // Power parameter index in HLW registers data
#define P               17  // Power index in HLW registers data
#define DUR             20  // Data Update REG
#define PATTERN_CHR_NUM (3)
#define HS              16  // High byte shift
#define MS              8   // Medium byte shift

#define OFF_RELAY 1
#define ON_RELAY  0

/**
 * @brief Initializes the Relay Pin.
 */
void relay_init(void);

/**
 * @brief Sets the state of the Relay.
 * 
 * @param state true to turn the relay on, false to turn it off.
 */
void relay_state(bool state);

/**
 * @brief Handles the HLW8032 data received.
 * 
 * @param HLW8032Regs Pointer to the HLW8032 registers data.
 * @param len Length of the data.
 */
void hlw_data_handle(uint8_t *HLW8032Regs, uint8_t len);
/**
 * @brief Monitors Overcurrent and generates a trip signal in case of overcurrent.
 */
void over_current_protection(void);

/**
 * @brief Monitors voltages and generates a trip signal in case of under or overvoltages.
 * todo : to be implemented
 */
void under_over_voltage_protection(void);
/**
 * @brief Get the Inspecting Power object
 * 
 * @return float 
 */
float getApparentPower(void);
/**
 * @brief Get the Powerfactor object
 * 
 * @return float 
 */
float getPowerfactor(void);
/**
 * @brief Calculate Reactive Power
 * 
 * @return float 
 */
float calculateReactivePower(void);
/**
 * @brief Check Updata Register value
 * 
 * @param HLW8032Regs 
 */
void checkUpdateRegData(uint8_t *HLW8032Regs);
/**
 * @brief Calculate System Count
 * 
 * @param HLW8032Regs 
 */
void calculateSystemPFCount(uint8_t *HLW8032Regs);
/**
 * @brief Calculate Pulse count for 1KWH
 * 
 * @return uint32_t 
 */
uint32_t calculatePulseCountFor1Kwh();
/**
 * @brief Calculate current Electricity 
 * 
 * @return float 
 */
float CurrentElectricityQuantity();
#endif /* HLW8032_BTS_H_ */
