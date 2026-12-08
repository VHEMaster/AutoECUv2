/*
 * config.c
 *
 *  Created on: Apr 5, 2024
 *      Author: VHEMaster
 */

#include "config_hw.h"
#include "main.h"
#include "config_extern.h"
#include "compiler.h"
#include "time.h"

#ifdef CORE_CM7
#include "config_gpio.h"
#endif /* CORE_CM7 */

#define ECU_CONFIG_SLEEP_IRQ_GROUPS    ((WAKEUP_PIN_IRQn + 32u) / 32u)

static struct {
  volatile bool active;
  uint32_t irq_enabled[ECU_CONFIG_SLEEP_IRQ_GROUPS];
  uint32_t systick_ctrl;
#ifdef CORE_CM7
  volatile bool poll_pending;
  uint32_t exti_mask;
  uint32_t tim6_cr1;
  uint32_t tim6_dier;
  uint32_t tim6_psc;
  uint32_t tim6_arr;
  uint32_t tim7_cr1;
#endif /* CORE_CM7 */
#ifdef CORE_CM4
  time_delta_us_t poll_period;
  time_us_t poll_last;
#endif /* CORE_CM4 */
}ecu_config_sleep;

static const IRQn_Type ecu_config_sleep_irqs[] = {
#ifdef CORE_CM7
  CM4_SEV_IRQn, HSEM1_IRQn, TIM6_DAC_IRQn,
  EXTI0_IRQn, EXTI3_IRQn, EXTI4_IRQn, EXTI9_5_IRQn, EXTI15_10_IRQn,
  SPI2_IRQn, SPI3_IRQn, SPI5_IRQn, SPI6_IRQn,
  DMA2_Stream1_IRQn, DMA2_Stream2_IRQn, DMA2_Stream3_IRQn, DMA2_Stream4_IRQn,
  MDMA_IRQn, QUADSPI_IRQn, FLASH_IRQn, ECC_IRQn,
#endif /* CORE_CM7 */
#ifdef CORE_CM4
  CM7_SEV_IRQn, HSEM2_IRQn,
  FDCAN1_IT0_IRQn, FDCAN1_IT1_IRQn, FDCAN_CAL_IRQn,
  DMA2_Stream2_IRQn, DMA2_Stream3_IRQn,
#endif /* CORE_CM4 */
};

#ifdef CORE_CM7
static void ecu_config_trigger_comm_irq(void);
static void ecu_config_trigger_slow_irq(void);
static void ecu_config_tim_100us_irq_cb(TIM_HandleTypeDef *htim);
static void ecu_config_sleep_tim6_period(time_delta_us_t poll_period);
#endif /* CORE_CM7 */

#ifdef CORE_CM7
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
  ecu_config_gpio_exti_call(GPIO_Pin);
}

INLINE void ecu_config_set_ignition_enabled(bool enabled) {
  //HAL_GPIO_WritePin(IGN_NEN_GPIO_Port, IGN_NEN_Pin, enabled ? GPIO_PIN_RESET : GPIO_PIN_SET);
  if(enabled) {
    IGN_NEN_GPIO_Port->BSRR = IGN_NEN_Pin << 16;
  } else {
    IGN_NEN_GPIO_Port->BSRR = IGN_NEN_Pin;
  }
}
#endif /* CORE_CM7 */

INLINE void ecu_config_iwgd_refresh(void) {
  IWDG_HandleTypeDef *hiwdg = NULL;

#ifdef CORE_CM7
  hiwdg = &hiwdg1;
#endif /* CORE_CM7 */

#ifdef CORE_CM4
  hiwdg = &hiwdg2;
#endif /* CORE_CM4 */

  if(hiwdg != NULL && hiwdg->Instance != NULL) {
    HAL_IWDG_Refresh(hiwdg);
  }
}

void ecu_config_ll_init(void)
{
#ifdef CORE_CM7
  __HAL_DBGMCU_FREEZE_TIM2();
  __HAL_DBGMCU_FREEZE_TIM5();
  __HAL_DBGMCU_FREEZE_TIM6();
  __HAL_DBGMCU_FREEZE_TIM7();
  __HAL_DBGMCU_FREEZE_IWDG1();
#endif /* CORE_CM7 */

#ifdef CORE_CM4
  __HAL_DBGMCU_FREEZE2_TIM2();
  __HAL_DBGMCU_FREEZE2_TIM5();
  __HAL_DBGMCU_FREEZE2_TIM6();
  __HAL_DBGMCU_FREEZE2_TIM7();
  __HAL_DBGMCU_FREEZE2_IWDG2();

  __HAL_DBGMCU_FREEZE2_FDCAN();
#endif /* CORE_CM4 */
}

void ecu_config_init_swi(void)
{
#ifdef CORE_CM7
  HAL_EXTI_SetConfigLine(&hexti1, &(EXTI_ConfigTypeDef){
    .Line = EXTI_LINE_1,
    .Mode = EXTI_MODE_CORE1_INTERRUPT | EXTI_MODE_CORE2_INTERRUPT,
    .Trigger = EXTI_TRIGGER_RISING,
  });

  HAL_EXTI_SetConfigLine(&hexti2, &(EXTI_ConfigTypeDef){
    .Line = EXTI_LINE_2,
    .Mode = EXTI_MODE_CORE1_INTERRUPT | EXTI_MODE_CORE2_INTERRUPT,
    .Trigger = EXTI_TRIGGER_RISING,
  });
#endif /* CORE_CM7 */

#ifdef CORE_CM4
  HAL_EXTI_GetHandle(&hexti1, EXTI_LINE_1);
  HAL_EXTI_GetHandle(&hexti2, EXTI_LINE_2);
#endif /* CORE_CM4 */
}

void ecu_config_init_counter(void)
{
#ifdef CORE_CM7
  htim2.Init.Period = TIME_TICKBASE_MASK;
  htim5.Init.Period = TIME_TIMEBASE_MASK;

  HAL_TIM_Base_Init(&htim5);
  HAL_TIM_Base_Init(&htim2);

#endif /* CORE_CM7 */

  time_init_tickbase(&TIM2->CNT);
  time_init_timebase(&TIM5->CNT);
}

#ifdef CORE_CM7
void ecu_config_start_counter(void)
{
  HAL_TIM_Base_Start(&htim2);
  HAL_TIM_Base_Start(&htim5);
}

static void ecu_config_tim_100us_irq_cb(TIM_HandleTypeDef *htim)
{
  static time_us_t slow_last = 0;
  time_us_t now = time_now_us();

  if(ecu_config_sleep.active) {
    ATOMIC_STORE(ecu_config_sleep.poll_pending, true);
    ecu_config_sleep_notify();
    return;
  }

  if(time_diff(now, slow_last) >= 1 * TIME_US_IN_MS) {
    ecu_config_trigger_slow_irq();
    slow_last = now;
  }
  ecu_config_trigger_comm_irq();
}
#endif /* CORE_CM7 */

void ecu_config_start_periodic_timers(void (*func_tim_slow_irq_cb)(void), void (*func_tim_comm_irq_cb)(void), pTIM_CallbackTypeDef func_tim_fast_irq_cb)
{
  HAL_EXTI_RegisterCallback(&hexti1, HAL_EXTI_COMMON_CB_ID, func_tim_comm_irq_cb);
  HAL_EXTI_RegisterCallback(&hexti2, HAL_EXTI_COMMON_CB_ID, func_tim_slow_irq_cb);
  HAL_EXTI_ClearPending(&hexti1, EXTI_TRIGGER_RISING);
  HAL_EXTI_ClearPending(&hexti2, EXTI_TRIGGER_RISING);

  HAL_NVIC_SetPriority(EXTI1_IRQn, NVIC_PRIO_EXTI1_COMM, 0);
  HAL_NVIC_EnableIRQ(EXTI1_IRQn);
  HAL_NVIC_SetPriority(EXTI2_IRQn, NVIC_PRIO_EXTI2_SLOW, 0);
  HAL_NVIC_EnableIRQ(EXTI2_IRQn);

#ifdef CORE_CM7
  HAL_TIM_RegisterCallback(&htim6, HAL_TIM_PERIOD_ELAPSED_CB_ID, ecu_config_tim_100us_irq_cb);
  HAL_TIM_RegisterCallback(&htim7, HAL_TIM_PERIOD_ELAPSED_CB_ID, func_tim_fast_irq_cb);

  __HAL_TIM_CLEAR_FLAG(&htim6, TIM_FLAG_UPDATE);
  __HAL_TIM_CLEAR_FLAG(&htim7, TIM_FLAG_UPDATE);
  HAL_TIM_Base_Start_IT(&htim6);
  HAL_TIM_Base_Start_IT(&htim7);
#endif /* CORE_CM7 */
}

#ifdef CORE_CM7
STATIC_INLINE void ecu_config_trigger_comm_irq(void)
{
  HAL_EXTI_GenerateSWI(&hexti1);
}

STATIC_INLINE void ecu_config_trigger_slow_irq(void)
{
  HAL_EXTI_GenerateSWI(&hexti2);
}

static void ecu_config_sleep_tim6_period(time_delta_us_t poll_period)
{
  uint32_t timer_clock = HAL_RCC_GetPCLK1Freq();
  uint32_t apb_divider = RCC->D2CFGR & RCC_D2CFGR_D2PPRE1;
  uint64_t ticks;
  uint32_t prescaler;
  uint32_t period;

  if((RCC->CFGR & RCC_CFGR_TIMPRE) == 0) {
    if(apb_divider != RCC_APB1_DIV1) {
      timer_clock *= 2u;
    }
  } else if(apb_divider <= RCC_APB1_DIV4) {
    timer_clock = HAL_RCC_GetHCLKFreq();
  } else {
    timer_clock *= 4u;
  }

  ticks = ((uint64_t)timer_clock * poll_period + TIME_US_IN_S - 1u) / TIME_US_IN_S;
  prescaler = CLAMP((ticks + 0xFFFFu) / 0x10000u, 1u, 0x10000u);
  period = CLAMP((ticks + prescaler - 1u) / prescaler, 1u, 0x10000u);

  TIM6->PSC = prescaler - 1u;
  TIM6->ARR = period - 1u;
  TIM6->EGR = TIM_EGR_UG;
  __HAL_TIM_CLEAR_FLAG(&htim6, TIM_FLAG_UPDATE);
}
#endif /* CORE_CM7 */

void ecu_config_sleep_enter(time_delta_us_t poll_period)
{
  uint32_t irq_mask[ECU_CONFIG_SLEEP_IRQ_GROUPS] = {0};
  uint32_t prim = EnterCritical();

  if(!ecu_config_sleep.active) {
    if(poll_period == 0) {
      poll_period = 20u * TIME_US_IN_MS;
    }

    ecu_config_sleep.active = true;
    ecu_config_sleep.systick_ctrl = SysTick->CTRL;
    HAL_SuspendTick();

    for(uint32_t i = 0; i < ITEMSOF(ecu_config_sleep_irqs); i++) {
      uint32_t irq = ecu_config_sleep_irqs[i];
      irq_mask[irq / 32u] |= 1u << (irq % 32u);
    }
    for(uint32_t i = 0; i < ITEMSOF(irq_mask); i++) {
      ecu_config_sleep.irq_enabled[i] = NVIC->ISER[i];
      NVIC->ICER[i] = UINT32_MAX;
      NVIC->ISER[i] = ecu_config_sleep.irq_enabled[i] & irq_mask[i];
    }

#ifdef CORE_CM7
    ecu_config_sleep.poll_pending = true;
    ecu_config_sleep.exti_mask = EXTI_D1->IMR1 & (FLEXIO1_INT_Pin | FLEXIO2_INT_Pin);
    CLEAR_BIT(EXTI_D1->IMR1, FLEXIO1_INT_Pin | FLEXIO2_INT_Pin);

    ecu_config_sleep.tim6_cr1 = TIM6->CR1;
    ecu_config_sleep.tim6_dier = TIM6->DIER;
    ecu_config_sleep.tim6_psc = TIM6->PSC;
    ecu_config_sleep.tim6_arr = TIM6->ARR;
    ecu_config_sleep.tim7_cr1 = TIM7->CR1;
    CLEAR_BIT(TIM7->CR1, TIM_CR1_CEN);
    CLEAR_BIT(TIM6->CR1, TIM_CR1_CEN);
    TIM6->DIER = 0;
    ecu_config_sleep_tim6_period(poll_period);
    TIM6->DIER = TIM_DIER_UIE;
    SET_BIT(TIM6->CR1, TIM_CR1_CEN);

    __HAL_RCC_C1_TIM2_CLK_SLEEP_ENABLE();
    __HAL_RCC_C1_TIM5_CLK_SLEEP_ENABLE();
    __HAL_RCC_C1_TIM6_CLK_SLEEP_ENABLE();
    __HAL_RCC_C1_SPI2_CLK_SLEEP_ENABLE();
    __HAL_RCC_C1_SPI3_CLK_SLEEP_ENABLE();
    __HAL_RCC_C1_SPI5_CLK_SLEEP_ENABLE();
    __HAL_RCC_C1_SPI6_CLK_SLEEP_ENABLE();
#endif /* CORE_CM7 */
#ifdef CORE_CM4
    ecu_config_sleep.poll_period = poll_period;
    ecu_config_sleep.poll_last = time_sub(time_now_us(), poll_period);
    __HAL_RCC_C2_FDCAN_CLK_SLEEP_ENABLE();
#endif /* CORE_CM4 */
    __DSB();
    __ISB();
  }

  ExitCritical(prim);
}

void ecu_config_sleep_exit(void)
{
  uint32_t prim = EnterCritical();

  if(ecu_config_sleep.active) {
#ifdef CORE_CM7
    CLEAR_BIT(TIM6->CR1, TIM_CR1_CEN);
    TIM6->DIER = 0;
    TIM6->PSC = ecu_config_sleep.tim6_psc;
    TIM6->ARR = ecu_config_sleep.tim6_arr;
    TIM6->EGR = TIM_EGR_UG;
    __HAL_TIM_CLEAR_FLAG(&htim6, TIM_FLAG_UPDATE);
    TIM6->DIER = ecu_config_sleep.tim6_dier;
    TIM6->CR1 = ecu_config_sleep.tim6_cr1;
    TIM7->CR1 = ecu_config_sleep.tim7_cr1;
    MODIFY_REG(EXTI_D1->IMR1, FLEXIO1_INT_Pin | FLEXIO2_INT_Pin, ecu_config_sleep.exti_mask);
#endif /* CORE_CM7 */

    ecu_config_sleep.active = false;
    SysTick->CTRL = ecu_config_sleep.systick_ctrl;
    for(uint32_t i = 0; i < ITEMSOF(ecu_config_sleep.irq_enabled); i++) {
      NVIC->ICER[i] = UINT32_MAX;
      NVIC->ISER[i] = ecu_config_sleep.irq_enabled[i];
    }
    __DSB();
    __ISB();
  }

  ExitCritical(prim);
}

void ecu_config_sleep_wait(void)
{
  CLEAR_BIT(SCB->SCR, SCB_SCR_SLEEPDEEP_Msk);
  __DSB();
  __WFI();
  __ISB();
}

bool ecu_config_sleep_poll(void)
{
#ifdef CORE_CM7
  return ATOMIC_EXCHANGE_ACQUIRE(ecu_config_sleep.poll_pending, false);
#endif /* CORE_CM7 */
#ifdef CORE_CM4
  time_us_t now = time_now_us();

  if(time_diff(now, ecu_config_sleep.poll_last) >= ecu_config_sleep.poll_period) {
    ecu_config_sleep.poll_last = now;
    return true;
  }

  return false;
#endif /* CORE_CM4 */
}

void ecu_config_sleep_notify(void)
{
  __DMB();
  __SEV();
}
