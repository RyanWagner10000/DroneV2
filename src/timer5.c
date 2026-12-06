/*
 * file: timer2.c
 * description: file that contains the helper functions for timer 5
 * author: Ryan Wagner
 * date: November 26, 2026
 * notes:
 */

#include "timer5.h"

/**
 * @brief Restart Timer5 Counter
 *
 * @param None
 *
 * @return None
 */
void restart_timer5(void)
{
    TIM5->CNT = 0;
    return;
}

/**
 * @brief Get Timer5 Counter
 *
 * @param None
 *
 * @return Timer5 counter value
 */
uint32_t get_timer5(void)
{
    return TIM5->CNT;
}

/**
 * @brief Initialize Timer5 peripheral
 *
 * @param None
 *
 * @return None
 */
void init_timer5(void)
{
    // Enable clock access to General Purpose Timer 5
    RCC->APB1ENR |= (1U << 3);

    // clock/((PSC+1)*(ARR+1)) = Frequency
    // 96,000,000/((95+1)*(0+1)) = 1000000Hz = 1us

    // Set Prescaler
    TIM5->PSC = 95U;

    // Set Auto-reload Register
    TIM5->ARR = 0xFFFFFFFF;

    // Trigger event to load the Prescalar and ARR
    TIM5->EGR |= (1U << 0);

    // Set counter to 0
    TIM5->CNT = 0;

    // Enable
    TIM5->CR1 |= (1U << 0);

    return;
}
