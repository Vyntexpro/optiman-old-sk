#ifndef SEMAPHORE_MUTEX_H_
#define SEMAPHORE_MUTEX_H_
#include "freertos/FreeRTOS.h"
#include <freertos/semphr.h>
extern TaskHandle_t xNodeWriteTask;
extern TaskHandle_t xNodeReadTask;
extern TaskHandle_t xTcpWriteTask;
extern TaskHandle_t xTcpReadTask;
extern TaskHandle_t xTcpConnectSocket;
extern TaskHandle_t xLcdChangeTask;
extern TaskHandle_t xBuzzerTask;
extern SemaphoreHandle_t xHawkBit_Semaphor_M;
extern SemaphoreHandle_t xSockets_Semaphor_M;
extern SemaphoreHandle_t xInstantNodeWriteFunc_M;
extern SemaphoreHandle_t xI2cSemaphore;
extern SemaphoreHandle_t xNetworkMutex;
extern TaskHandle_t xNeedleTimeTask;
extern TaskHandle_t xOperatorMonitorTask;
extern TaskHandle_t xWifiReinitTask;
extern SemaphoreHandle_t fram_mutex;

/**
 * @brief Create semaphore objects for Create ,close socket and instantwritefunc 
 */
void create_semaphore(void);
/**
 * @brief Function is used to attempt to take the semaphore.
 * 
 * @param param 
 * @return * void 
 */
void HawkBit_SemaphoreTake(void *param);
/**
 * @brief Function is used to attempt to give the semaphore.
 * 
 * @param param 
 */
void HawkBit_SemaphoreGive(void *param);
/**
 * @brief 
 * 
 */
void tcp_task_suspend(void);
/**
 * @brief 
 * 
 */
void tcp_task_resume(void);
/**
 * @brief 
 * 
 */
void node_task_suspend(void);
/**
 * @brief 
 * 
 */
void node_task_resume(void);
/**
 * @brief Get the I2c lock object
 * 
 * @param param 
 */
void get_I2c_lock(void *param);
/**
 * @brief Return the I2c lock object
 * 
 * @param param 
 */
void return_I2c_lock(void *param);

#endif  //SEMAPHORE_MUTEX_H_