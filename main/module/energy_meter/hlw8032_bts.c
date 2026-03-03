#include "energy_meter/hlw8032_bts.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "semaphore_mutex.h"
#include "mesh/node_dev_write.h"
#include "tcp/tcp_definitions.h"
#include "main.h"
#include <math.h>
//******************************************************************/
//         Energy Variables
//******************************************************************/
#define MAX_VALUE_OF_PF_REG 65536

uint64_t systemPF      = 0U;
uint32_t pfK           = 0U;
uint16_t uartPFRegData = 0U;
//******************************************************************/
//         Multiplying Factors
//******************************************************************/

#define VoltR1                1880000  //Voltage divider Upstream resistors 470K*4  1880K
#define VoltR2                1000000  //Voltage divider downstream resistors  1K
#define CurrentRF             0.001
#define MinimumMachineCurrent 2

#define SMARTKNIT_REV6

#ifdef SMARTKNIT_REV5
#define Relay 27
#elif defined(SMARTKNIT_REV6)
#define Relay 14
#endif
static const char *TAG = "HLW TASK BTS:";

float VF = (float)VoltR1 / (float)VoltR2;      // 1880000/1000000 = 1.88
float CF = 1.0 / ((float)CurrentRF * 1000.0);  //  1.0/0.001*1000.0 = 1

float Vmf = 224.3 / 220.5;
//float Imf=0.414/0.417;  //Imf=0.434/0.417;
float Imf = 0.434 / 0.435;
//float Pmf=95.73/92.12;  //98.73/92.12;
float Pmf = 98.73 / 92.12;

float Emf    = 0.193 / 0.184;  //0.190
float PFData = 1;

uint64_t current_time = 0;


#define ACTIVE_NEEDLE_POWER  20
#define REST_TIME_ALLOWED_MS 5000  // Define the allowed rest time in milliseconds
//--------------------------------------------------------------------/

//********************************************************************/
//        HLW8032 Registers
//********************************************************************/
uint32_t VoltPar;
uint32_t VoltData;

uint32_t CurrentPar;
uint32_t CurrentData;

uint32_t PowerPar;
uint32_t PowerData;
//--------------------------------------------------------------------/

//********************************************************************/
//       Electrical Energy related Variables
//********************************************************************/
float MaxCurrent   = 10.0;
float OverVoltage  = 255.0;
float UnderVoltage = 190.0;
//-------------------------------------------------------------------/

static void calc_voltage(uint8_t *HLW8032Regs);
static void calc_current(uint8_t *HLW8032Regs);
static void calc_power(uint8_t *HLW8032Regs);
/**
 * @brief Function to get needle downtime
 * 
 */
static void needle_down_time_task();
/**
 * @brief Start Calculation of the needle time
 * 
 * @param active_needle_time current needle time
 * @param prev_time previous time
 * @param needle_time_running flag to indicate if needle is running or not
 * @param current_time current time 
 */
static void startNeedleTime(uint64_t *active_needle_time, uint64_t *prev_time, bool *needle_time_running, uint64_t current_time);
/**
 * @brief STOP the calculation of the needle time
 * 
 * @param needle_time_running Time at which the machine draws current from a certain limit 
 */
static void stopNeedleTime(bool *needle_time_running);
void relay_state(bool state)
{
    if (!state)
    {
        gpio_set_level(Relay, OFF_RELAY);
    }
    else
    {
        gpio_set_level(Relay, ON_RELAY);
    }
}

void relay_init(void)
{
    gpio_pad_select_gpio(Relay);
    gpio_set_direction(Relay, GPIO_MODE_OUTPUT);
}
bool CheckSum(uint8_t *HLW8032Regs)
{
    uint8_t check = 0, a = 0;

    for (a = 2; a <= 22; a++)
    {
        check = check + HLW8032Regs[a];
    }
    if (check == HLW8032Regs[23])
    {
        return true;
    }
    else
    {
        return false;
    }
}
void hlw_data_handle(uint8_t *HLW8032Regs, uint8_t len)
{
    int i = 0;
    while (HLW8032Regs[i] != 0x5A && i < len)  // 'check byte' is always '0x5A' and present on index '1' of frame. (index ranges: 0 --> n)
        i++;

    // printf("check byte len <%u>\r\n", len);
    if ((HLW_DATA_SIZE - i) > len || i == 0)  // complete frame of 24 bytes not present in data
        return;

    // printf("checksum\r\n");
    if (CheckSum(&HLW8032Regs[i - 1]) == false)
    {
        ESP_LOGI(TAG, "CheckSum Failed");
        return;
    }

    // printf("checksum pass\r\n");
    calc_voltage(&HLW8032Regs[i - 1]);
    //****************************************/
    calc_current(&HLW8032Regs[i - 1]);
    // over_current_protection();
    //****************************************/
    calc_power(&HLW8032Regs[i - 1]);
    // //****************************************/
    ESP_LOGD(TAG, "Voltage: [%f]\r\n", device_data.energy_parameter.volts);
    ESP_LOGD(TAG, "Current: [%f]\r\n", device_data.energy_parameter.current);
    ESP_LOGD(TAG, "Power: [%f]\r\n", device_data.energy_parameter.power);
#if ENERGY_ENABLE
    static bool GetEnergy = true;
    if (GetEnergy)
    {
        ESP_LOGD(TAG, "Getting energy from FRAM");
        GetEnergyValue(&device_data.energy_parameter.prev_energy_kwh);
        GetEnergy = false;
    }
    checkUpdateRegData(&HLW8032Regs[i - 1]);
    calculateSystemPFCount(&HLW8032Regs[i - 1]);
    device_data.energy_parameter.total_energy_kwh = device_data.energy_parameter.prev_energy_kwh + CurrentElectricityQuantity();
    SaveEnergyValue(&device_data.energy_parameter.total_energy_kwh);
#endif
    if (xNeedleTimeTask == NULL)
    {
        xTaskCreate(needle_down_time_task, "needle_down_time_task", 1024 * 6, NULL, (CONFIG_TASK_DEFAULT_PRIORITY - 1), &xNeedleTimeTask);
    }
    device_data.energy_parameter.is_hlw_connected = true;
}

//********** Voltage Calculation **********/
void calc_voltage(uint8_t *HLW8032Regs)
{
    VoltPar = ((uint32_t)HLW8032Regs[VP] << HS) + ((uint32_t)HLW8032Regs[VP + 1] << MS) + HLW8032Regs[VP + 2];
    if (HLW8032Regs[DUR] & (1 << 6))
    {
        VoltData = ((uint32_t)HLW8032Regs[V] << HS) + ((uint32_t)HLW8032Regs[V + 1] << MS) + HLW8032Regs[V + 2];
    }
    device_data.energy_parameter.volts = (((float)VoltPar / (float)VoltData) * VF) * Vmf;
}

//********** Current Calculation **********/
void calc_current(uint8_t *HLW8032Regs)
{
    CurrentPar = ((uint32_t)HLW8032Regs[IP] << HS) + ((uint32_t)HLW8032Regs[IP + 1] << MS) + HLW8032Regs[IP + 2];
    if (HLW8032Regs[DUR] & (1 << 5))
    {
        CurrentData = ((uint32_t)HLW8032Regs[I] << HS) + ((uint32_t)HLW8032Regs[I + 1] << MS) + HLW8032Regs[I + 2];
    }
    device_data.energy_parameter.current = (((float)CurrentPar / (float)CurrentData) * CF) * Imf;
}

//********** Power Calculation ***********/
void calc_power(uint8_t *HLW8032Regs)
{
    if (device_data.energy_parameter.current < 0.05)
    {
        device_data.energy_parameter.power = 0.00;
    }
    else
    {
        PowerPar = ((uint32_t)HLW8032Regs[PP] << HS) + ((uint32_t)HLW8032Regs[PP + 1] << MS) + HLW8032Regs[PP + 2];
        if (HLW8032Regs[DUR] & (1 << 4))
        {
            PowerData                          = ((uint32_t)HLW8032Regs[P] << HS) + ((uint32_t)HLW8032Regs[P + 1] << MS) + HLW8032Regs[P + 2];
            device_data.energy_parameter.power = ((PowerPar / PowerData) * VF * CF) * Pmf;
            // device_data.energy_parameter.power = ((PowerPar / PowerData) * VF * CF);
        }
    }
}
//********** Over Current Protection ***********/
void over_current_protection(void)
{
    //* Over Current Protection
    if (((device_data.energy_parameter.current) >= (device_data.energy_parameter.maximum_current)) && (device_data.energy_parameter.is_hlw_connected))
    {
        ESP_LOGE(TAG, "Over Current Occured");
        relay_state(false);
        device_data.operation_mode_screen = TRIP_SCREEN;
        device_data.rgb_led_flag          = TRIP_ERROR_FLAG;
        xTaskNotifyGive(xBuzzerTask);
        device_data.energy_parameter.is_hlw_connected = false;
    }
}
//********** Get Inspecting Power  ***********/
float getApparentPower(void)
{
    float vol     = (float)device_data.energy_parameter.volts;
    float current = (float)device_data.energy_parameter.current;
    return (vol * current);
}
float calculateReactivePower()
{
    float reactivePower = sqrt(pow(getApparentPower(), 2) - pow(device_data.energy_parameter.power, 2));
    return (reactivePower > 0) ? reactivePower : 0;
}
//********** Get Power Factor  ***********/
float getPowerfactor(void)
{
    float PowerFactor = 0;
    if (getApparentPower() > 0.0)
    {
        PowerFactor = (device_data.energy_parameter.power / getApparentPower());
    }
    if (PowerFactor > 1)
    {
        return 1;
    }
    if (PowerFactor < 0)
    {
        return 0;
    }
    return PowerFactor;
}
//********** Get Power Factor  ***********/
void checkUpdateRegData(uint8_t *HLW8032Regs)
{
    static uint8_t prevDataUpdateReg = 0;                 // Static variable to store the previous value of the data update register
    uint8_t dataUpdateReg            = HLW8032Regs[DUR];  // DUR is a defined constant representing the index of the data update register
    if ((dataUpdateReg & 0x80) != (prevDataUpdateReg & 0x80))
    {
        pfK++;
        prevDataUpdateReg = dataUpdateReg;
    }
}

void calculateSystemPFCount(uint8_t *HLW8032Regs)
{
    uint8_t msb     = HLW8032Regs[21];
    uint8_t lsb     = HLW8032Regs[22];
    uint16_t result = (uint16_t)((msb << 8) | lsb);
    systemPF        = 65536UL * pfK + result;
}
//********** Get Pulse Count for 1 KWh ***********/
uint32_t calculatePulseCountFor1Kwh()
{
    float reciprocalPowerPar  = 1.0 / PowerPar;
    float reciprocalVF_CF     = 1.0 / (VF * CF);
    uint32_t pulseCountOf1Kwh = (uint32_t)(reciprocalPowerPar * reciprocalVF_CF * 1000000000 * 3600);
    return pulseCountOf1Kwh;
}
//********** Get Current Electricity Quantity  ***********/
float CurrentElectricityQuantity()
{
    float currentQuantity = (float)((float)systemPF / (float)calculatePulseCountFor1Kwh());
    return currentQuantity;
}
// Function to start counting needle time
static void startNeedleTime(uint64_t *active_needle_time, uint64_t *prev_time, bool *needle_time_running, uint64_t current_time)
{
    *needle_time_running = true;
    *prev_time           = current_time;
}

// Function to stop counting needle time
static void stopNeedleTime(bool *needle_time_running)
{
    *needle_time_running = false;
}

// Function to update average power and current
static void updateAverages(float *average_power, float *average_current, uint64_t *iteration_count)
{
    *average_power += device_data.energy_parameter.power;
    *average_current += device_data.energy_parameter.current;
    (*iteration_count)++;
}

// Function to accumulate and normalize total time
static void accumulateAndNormalizeTime(uint64_t hours, uint64_t minutes, uint64_t seconds, uint64_t *total_hours, uint64_t *total_minutes, uint64_t *total_seconds)
{
    *total_hours += hours;
    *total_minutes += minutes;
    *total_seconds += seconds;

    *total_minutes += *total_seconds / 60;
    *total_seconds %= 60;
    *total_hours += *total_minutes / 60;
    *total_minutes %= 60;
}

// Function to log and store time
static void logAndStoreTime(const char *time_label, uint64_t hours, uint64_t minutes, uint64_t seconds, char *time_str, size_t str_size)
{
    snprintf(time_str, str_size, "%02llu :%02llu :%02llu", hours, minutes, seconds);
    ESP_LOGI(TAG, "%s time: %02llu:%02llu:%02llu (HH:MM:SS)", time_label, hours, minutes, seconds);
}

// Function to handle needle time updates
static void handleNeedleTimeUpdates(float current, uint64_t *active_needle_time, uint64_t *prev_time,
                                    bool *needle_time_running, uint64_t current_time, float *average_power, float *average_current,
                                    uint64_t *iteration_count, uint64_t *total_hours, uint64_t *total_minutes, uint64_t *total_seconds)
{
    if (current > device_data.energy_parameter.initial_current)
    {
        if (!*needle_time_running)
        {
            startNeedleTime(active_needle_time, prev_time, needle_time_running, current_time);
        }
        else
        {
            updateAverages(average_power, average_current, iteration_count);
            *active_needle_time += current_time - *prev_time;
            *prev_time = current_time;
        }
        device_data.energy_parameter.is_reading_available = false;
    }
    else
    {
        if (*needle_time_running)
        {
            device_data.energy_parameter.average_power      = (*average_power) / (*iteration_count);
            device_data.energy_parameter.average_current    = (*average_current) / (*iteration_count);
            device_data.energy_parameter.active_needle_time = (float)(*active_needle_time) / (1000000);
            ESP_LOGE(TAG, "Active Needle Time %f minutes ", device_data.energy_parameter.active_needle_time);
            stopNeedleTime(needle_time_running);
            if (device_data.is_socket_connected)
            {
                *active_needle_time = 0;
            }
            *average_power                                    = 0;
            *average_current                                  = 0;
            *iteration_count                                  = 0;
            device_data.energy_parameter.is_reading_available = true;
        }
    }
}
// Function to sum needle time if socket is not connected
void SumNeedleTimeIfSocketDisconnected()
{
    if (!device_data.is_socket_connected)
    {
        float storedNeedleTime = 0;
        GetNeedleTime(&storedNeedleTime);
        device_data.energy_parameter.active_needle_time += storedNeedleTime;
        SaveNeedleTime(&(device_data.energy_parameter.active_needle_time));
    }
}

// Function to reset needle time after transfer
void ResetNeedleTimeAfterTransfer()
{
    // Reset the stored needle time in FRAM
    float resetValue = 0;
    SaveNeedleTime(&resetValue);
    device_data.energy_parameter.active_needle_time = 0;
}

// Function to periodically save needle time to FRAM
void PeriodicallySaveNeedleTime(float needleTime)
{
    static uint64_t last_save_time = 0;
    uint64_t current_time          = esp_timer_get_time();

    if ((current_time - last_save_time) > 1000000)
    {
        SaveNeedleTime(&needleTime);
        ESP_LOGI(TAG, "Saving needle time %f\n", needleTime);
        last_save_time = current_time;
    }
}
static void needle_down_time_task()
{
    // Static Variables
    static uint64_t active_needle_time = 0;
    static uint64_t prev_time          = 0;
    static uint64_t iteration_count    = 0;
    static bool needle_time_running    = false;
    static float average_power         = 0.0;
    static float average_current       = 0.0;
    static uint64_t total_hours        = 0;
    static uint64_t total_minutes      = 0;
    static uint64_t total_seconds      = 0;
    // Retrieve the last saved needle time during startup
    float storedNeedleTime = 0;
    GetNeedleTime(&storedNeedleTime);
    ESP_LOGW(TAG, "Needle Time save in the FRAM previously   %f in minutes ", storedNeedleTime);

    if (storedNeedleTime > 0)
    {
        device_data.energy_parameter.active_needle_time = (float)(storedNeedleTime);
        active_needle_time += (uint64_t)(storedNeedleTime * 60.0 * 1000000);  // Convert back to microseconds
        device_data.energy_parameter.is_reading_available = true;
    }

    while (1)
    {
        uint64_t current_time = esp_timer_get_time();
        // Update needle time based on current
        handleNeedleTimeUpdates(device_data.energy_parameter.current, &active_needle_time, &prev_time, &needle_time_running,
                                current_time, &average_power, &average_current, &iteration_count, &total_hours, &total_minutes, &total_seconds);
        // SumNeedleTimeIfSocketDisconnected();
        // Periodically save needle time to FRAM
        PeriodicallySaveNeedleTime((float)active_needle_time / (60.0 * 1000000));  // Convert to minutes before saving
        if (device_data.energy_parameter.is_reading_available && device_data.is_access_token_received && device_data.is_socket_connected)
        {
            if (xSemaphoreTake(xInstantNodeWriteFunc_M, portMAX_DELAY))
            {
                ESP_LOGI(TAG, "Average current: %f, Average power: %f, Total needle time: %02llu:%02llu:%02llu (HH:MM:SS)", device_data.energy_parameter.average_current, device_data.energy_parameter.average_power, total_hours, total_minutes, total_seconds);
                instant_node_write_task(KSendEnergyParameter);
                xSemaphoreGive(xInstantNodeWriteFunc_M);
            }
            device_data.energy_parameter.is_reading_available = false;
            ResetNeedleTimeAfterTransfer();
            active_needle_time = 0;
        }
        vTaskDelay(100 / portTICK_RATE_MS);
    }
}
