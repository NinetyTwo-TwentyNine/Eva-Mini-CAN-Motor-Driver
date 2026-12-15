
#include "ext_comm.h"

static char ext_comm_string[EXT_COMM_BUFFER_SIZE];

static volatile uint8_t ext_comm_slave_selected = 0, ext_comm_slave_request_index = 0;
static volatile uint64_t ext_comm_slave_last_activity = 0;

static volatile uint8_t ext_comm_slave_sending_index = 0, ext_comm_slave_response_ok = 0;
static volatile uint16_t ext_comm_slave_tx_index = 0;


static void ext_comm_slave_clear_errors(void)
{
    if (LL_SPI_IsActiveFlag_RXNE(EXT_COMM_SLAVE_SPI))
    {
        LL_SPI_ReceiveData8(EXT_COMM_SLAVE_SPI);
    }
    if (LL_SPI_IsActiveFlag_OVR(EXT_COMM_SLAVE_SPI))
    {
        LL_SPI_ClearFlag_OVR(EXT_COMM_SLAVE_SPI);
    }
}

static void ext_comm_slave_reset_state(void)
{
    ext_comm_slave_request_index = 0;
	
    ext_comm_slave_sending_index = 0;
    ext_comm_slave_response_ok = 0;

    ext_comm_slave_tx_index = 0;
}


static void ext_comm_slave_write_dummy(void)
{
    if (LL_SPI_IsActiveFlag_TXE(EXT_COMM_SLAVE_SPI))
		{
			LL_SPI_TransmitData8(EXT_COMM_SLAVE_SPI, 0x00);
		}
}

static void ext_comm_slave_write_next_string_byte(void) // Load the next string character, if the transmit register is empty
{
    if (!LL_SPI_IsActiveFlag_TXE(EXT_COMM_SLAVE_SPI))
    {
        return;
    }

    uint8_t next_byte = (uint8_t)ext_comm_string[ext_comm_slave_tx_index++];

    LL_SPI_TransmitData8(EXT_COMM_SLAVE_SPI, next_byte);

    if (next_byte == '\0')
    {
        ext_comm_slave_reset_state();
    }
}


static void ext_comm_slave_spi_reset(void) // Encountered issues with spi clock desync, so this 'fix' needs to be implemented
{
		uint32_t spi_periph;
		IRQn_Type spi_irq;
		if (EXT_COMM_SLAVE_SPI == SPI1)
		{
			spi_periph = LL_APB2_GRP1_PERIPH_SPI1;
			spi_irq = SPI1_IRQn;
		}
		else
		{
			spi_periph = LL_APB1_GRP1_PERIPH_SPI2;
			spi_irq = SPI2_IRQn;
		}

    // Fully reset SPI
		if (EXT_COMM_SLAVE_SPI == SPI1)
		{
			LL_APB2_GRP1_ForceReset(spi_periph);
			LL_APB2_GRP1_ReleaseReset(spi_periph);
		}
		else
		{
			LL_APB1_GRP1_ForceReset(spi_periph);
			LL_APB1_GRP1_ReleaseReset(spi_periph);
		}

    // Restore SPI configuration
    LL_SPI_InitTypeDef SPI_InitStruct = {0};
    SPI_InitStruct.TransferDirection = LL_SPI_FULL_DUPLEX;
    SPI_InitStruct.Mode = LL_SPI_MODE_SLAVE;
    SPI_InitStruct.DataWidth = LL_SPI_DATAWIDTH_8BIT;
    SPI_InitStruct.ClockPolarity = LL_SPI_POLARITY_LOW;
    SPI_InitStruct.ClockPhase = LL_SPI_PHASE_1EDGE;
    SPI_InitStruct.NSS = LL_SPI_NSS_SOFT;
    SPI_InitStruct.BitOrder = LL_SPI_MSB_FIRST;
    SPI_InitStruct.CRCCalculation = LL_SPI_CRCCALCULATION_DISABLE;
    SPI_InitStruct.CRCPoly = 10;
    LL_SPI_Init(EXT_COMM_SLAVE_SPI, &SPI_InitStruct);

    NVIC_ClearPendingIRQ(spi_irq);
}
void ext_comm_slave_nss_changed(uint8_t selected)
{
    if (selected)
    {
        ext_comm_slave_selected = 1;
        ext_comm_slave_reset_state();
			
				LL_SPI_EnableIT_RXNE(EXT_COMM_SLAVE_SPI);
				LL_SPI_Enable(EXT_COMM_SLAVE_SPI);
			
        ext_comm_slave_clear_errors();
        ext_comm_slave_write_dummy();
    }
    else
    {
        ext_comm_slave_selected = 0;
        ext_comm_slave_reset_state();
			
				LL_SPI_DisableIT_RXNE(EXT_COMM_SLAVE_SPI);
				LL_SPI_Disable(EXT_COMM_SLAVE_SPI);
						
				ext_comm_slave_spi_reset();
    }
}


void ext_comm_slave_process(void)
{
    if (!ext_comm_slave_selected) return;
	
		if (ext_comm_slave_selected && (sys_timer - ext_comm_slave_last_activity >= EXT_COMM_SLAVE_TIMEOUT))
		{
				ext_comm_slave_reset_state();
				ext_comm_slave_last_activity = sys_timer;

				ext_comm_slave_clear_errors();
				ext_comm_slave_write_dummy();
			
				return; // not resetting spi_comm_slave_selected: if NSS is still physically LOW, the master is still asserting chip select.
		}
		
		if (ext_comm_slave_sending_index != 1) return;

    int string_length = snprintf(
        ext_comm_string,
        sizeof(ext_comm_string),

        "\""
        "Экран: %s;\n"
        "Сеялка: %s; Бункер: %s;\n"
        "Норма: %.1f кг/га;\n"
        "Вентилятор: %.1f об/мин;\n"
        "Мотор: %.1f об/мин;\n"
        "Скорость: %.2f км/ч;\n"
        "Площадь за сессию: %.2f га"
        "\"",

        main_ui_on ? "ВКЛ" : "ВЫКЛ",
        current_state_seeder_down ? "ОПУЩЕНА" : "ПОДНЯТА",
        current_state_bunker_full ? "НЕ ПУСТОЙ" : "ПУСТОЙ",

        current_quota,
        current_fan_speed,
        current_actual_motor_speed,
        current_seeder_speed,
        getUserParameterFloat(USER_PARAM_AREA_SESSION)
    );

    // CS may have gone HIGH while snprintf() was running.
    if (!ext_comm_slave_selected) return;
		
		if (!LL_SPI_IsActiveFlag_TXE(EXT_COMM_SLAVE_SPI)) return;

    if (string_length >= 0 && string_length <= EXT_COMM_BUFFER_SIZE - 1)
    {
        ext_comm_slave_response_ok = 1;
    }
    else
    {
        ext_comm_slave_response_ok = 0;
    }

		ext_comm_slave_sending_index = 2;
    ext_comm_slave_tx_index = 0;

    // The status byte
    if (ext_comm_slave_response_ok)
    {
        LL_SPI_TransmitData8(EXT_COMM_SLAVE_SPI, DEVICE_COMM_RESPONSE_OK);
    }
    else
    {
        LL_SPI_TransmitData8(EXT_COMM_SLAVE_SPI, DEVICE_COMM_RESPONSE_FAIL);
    }
}


void ext_comm_slave_interrupt_handler(void)
{
    if (LL_SPI_IsActiveFlag_RXNE(EXT_COMM_SLAVE_SPI))
    {
				ext_comm_slave_last_activity = sys_timer;
        uint8_t rx = LL_SPI_ReceiveData8(EXT_COMM_SLAVE_SPI);

        if (ext_comm_slave_selected)
        {
						switch(ext_comm_slave_sending_index)
						{
							case 0: // Receiving the two-byte request
							{
                if (ext_comm_slave_request_index == 0)
                {
                    if (rx == EXT_COMM_REQUEST_BYTE_0)
                    {
                        ext_comm_slave_request_index = 1;
                    }
										else if (rx != 0)
										{
											volatile uint8_t wth_check = 1;
										}
                }
                else if (ext_comm_slave_request_index == 1)
                {
                    if (rx == EXT_COMM_REQUEST_BYTE_1)
                    {
                        ext_comm_slave_request_index = 2;
												ext_comm_slave_sending_index = 1;
                    }
                    else
                    {
                        ext_comm_slave_request_index = 0;
                    }
                }
							}
							break;
							case 2: // The master has just clocked the status byte => prepare the first string character for the next transfer
							{
                if (ext_comm_slave_response_ok)
                {
                    ext_comm_slave_tx_index = 0;
                    ext_comm_slave_sending_index = 3;

                    ext_comm_slave_write_next_string_byte();
                }
								else
								{
										ext_comm_slave_sending_index = 0;
								}
							}
							break;
							case 3: // A string character has just been transmitted => prepare the next character
							{
                ext_comm_slave_write_next_string_byte();
							}
							break;
						}
        }
    }

    if (LL_SPI_IsActiveFlag_OVR(EXT_COMM_SLAVE_SPI))
    {
        ext_comm_slave_clear_errors();
    }
		/*
    if (LL_SPI_IsActiveFlag_TXE(EXT_COMM_SLAVE_SPI))
    {
        ext_comm_slave_write_dummy();
    }
		*/
}
