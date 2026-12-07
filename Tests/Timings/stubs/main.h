#ifndef TEST_MAIN_H_
#define TEST_MAIN_H_

#include <stdint.h>
#include <stddef.h>
#include <math.h>

#define __CORTEX_M 0
#define __SCB_DCACHE_LINE_SIZE 32u
#define __IO volatile

typedef struct { uint32_t opaque; } ADC_HandleTypeDef;
typedef struct { uint32_t opaque; } HRTIM_HandleTypeDef;
typedef struct { uint32_t opaque; } SPI_HandleTypeDef;
typedef struct { uint32_t opaque; } QSPI_HandleTypeDef;
typedef struct { uint32_t opaque; } QSPI_CommandTypeDef;
typedef struct { uint32_t opaque; } QSPI_MemoryMappedTypeDef;
typedef struct { uint32_t opaque; } QSPI_AutoPollingTypeDef;

typedef struct {
  uint32_t BSRR;
  uint32_t IDR;
  uint32_t ODR;
} GPIO_TypeDef;

typedef struct {
  uint32_t PSC;
} TIM_TypeDef;

typedef struct TIM_HandleTypeDef TIM_HandleTypeDef;
typedef void (*pTIM_CallbackTypeDef)(TIM_HandleTypeDef *htim);

struct TIM_HandleTypeDef {
  TIM_TypeDef *Instance;
  void *usrdata[2];
  pTIM_CallbackTypeDef callback;
  uint32_t deadline;
  int enabled;
};

typedef int IRQn_Type;
typedef enum { HAL_OK = 0, HAL_ERROR = 1 } HAL_StatusTypeDef;
#define HAL_TIM_PERIOD_ELAPSED_CB_ID 0

typedef struct { uint32_t CR; } DBGMCU_TypeDef;
extern DBGMCU_TypeDef test_debugmcu;
#define DBGMCU (&test_debugmcu)

extern uint32_t test_primask;
static inline uint32_t __get_PRIMASK(void) { return test_primask; }
static inline void __disable_irq(void) { test_primask = 1u; }
static inline void __enable_irq(void) { test_primask = 0u; }
void test_breakpoint(void);
#define __BKPT(value) test_breakpoint()

static inline uint32_t __RBIT(uint32_t value)
{
  uint32_t reversed = 0;
  for(unsigned i = 0; i < 32; i++) {
    reversed = (reversed << 1u) | (value & 1u);
    value >>= 1u;
  }
  return reversed;
}

static inline uint32_t __CLZ(uint32_t value)
{
  return value ? (uint32_t)__builtin_clz(value) : 32u;
}

HAL_StatusTypeDef HAL_TIM_RegisterCallback(TIM_HandleTypeDef *htim, int callback_id,
    pTIM_CallbackTypeDef callback);

#endif
