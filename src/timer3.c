/*
 * file: timer11.c
 * description: file that contains the helper functions for timer 3
 * author: Ryan Wagner
 * date: October 1, 2026
 * notes:
 */

#include "timer3.h"

volatile uint8_t ONE_SEC_FLAG = 0;
volatile uint8_t TENTH_SEC_FLAG = 0;

/**
 * @brief Restart the one second timer counter
 *
 * @param None
 *
 * @return None
 */
void restart_tenth_sec_timer(void)
{
    TIM3->CNT = 0;
    ONE_SEC_FLAG = 0;
    return;
}

/**
 * @brief Reset the interrupt flag for the 1 second timer
 *
 * @param None
 *
 * @return None
 */
void reset_one_sec_flag(void)
{
    ONE_SEC_FLAG = 0;
}

/**
 * @brief Set the 1 second timer interrupt flag to 1
 *
 * @param None
 *
 * @return None
 */
void set_one_sec_flag(void)
{
    ONE_SEC_FLAG = 1;
}

/**
 * @brief Get the value of the 1 second timer interrupt flag
 *
 * @param None
 *
 * @return None
 */
uint8_t get_one_sec_flag(void)
{
    return ONE_SEC_FLAG;
}

/**
 * @brief Reset the interrupt flag for the 1/10 second interrupt
 *
 * @param None
 *
 * @return None
 */
void reset_tenth_sec_flag(void)
{
    TENTH_SEC_FLAG = 0;
}

/**
 * @brief Set the 1/10 second interrupt flag to 1
 *
 * @param None
 *
 * @return None
 */
void set_tenth_sec_flag(void)
{
    TENTH_SEC_FLAG = 1;
}

/**
 * @brief Get the value of the 1/10 second interrupt flag
 *
 * @param None
 *
 * @return None
 */
uint8_t get_tenth_sec_flag(void)
{
    return TENTH_SEC_FLAG;
}

/**
 * @brief Initialize Timer3 peripheral
 *
 * @param None
 *
 * @return None
 */
void init_timer3(void)
{
    // Enable clock access to General Purpose Timer 3
    RCC->APB1ENR |= (1U << 1);

    // clock/((PSC+1)*(ARR+1)) = Frequency
    // 96,000,000/((959+1)*(9999+1)) = 10Hz = 0.1s

    // Set Prescaler
    // TIM3->PSC = 9599U;
    TIM3->PSC = 959U;

    // Set Auto-reload Register
    TIM3->ARR = 9999U;

    // Set counter to 0
    TIM3->CNT = 0;

    // Trigger event to load the Prescalar and ARR
    TIM3->EGR |= (1U << 0);

    // Reset the status register
    TIM3->SR = 0;

    // Enable update interrupt
    TIM3->DIER |= (1U << 0);

    // Enable NVIC Interrupt
    NVIC_SetPriority(TIM3_IRQn, 1);
    NVIC_EnableIRQ(TIM3_IRQn);

    // Enable
    TIM3->CR1 |= (1U << 0);

    return;
}
