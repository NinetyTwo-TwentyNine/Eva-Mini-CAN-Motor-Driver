
#ifndef _EXT_COMM_H
#define _EXT_COMM_H

#include "stm32f1xx_ll_spi.h"
#include "main.h"

#define EXT_COMM_BUFFER_SIZE          512

#define EXT_COMM_SLAVE_TIMEOUT 				400

void ext_comm_slave_process(void);
void ext_comm_slave_interrupt_handler(void); // Called from EXTI
void ext_comm_slave_nss_changed(uint8_t selected); // Called from SPI_IRQ

#endif // _EXT_COMM_H
