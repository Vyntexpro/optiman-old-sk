#ifndef HLW8032_H_
#define HLW8032_H_

#define SMARTKNIT_REV6
#ifdef SMARTKNIT_REV5
#define HLW_TXD         27
#define HLW_RXD         32
#define EX_UART_NUM_HLW UART_NUM_1
#elif defined(SMARTKNIT_REV6)
#define HLW_TXD         UART_PIN_NO_CHANGE
#define HLW_RXD         38
#define EX_UART_NUM_HLW UART_NUM_2
#endif

#define HLW_RTS (UART_PIN_NO_CHANGE)
#define HLW_CTS (UART_PIN_NO_CHANGE)

#define BUF_SIZE_HLW    1024
#define RD_BUF_SIZE_HLW (BUF_SIZE_HLW)
/**
 * @brief HLW Module pin and peripherial init
 * 
 */
void hlw_init(void);

#endif  //HLW8032_H_