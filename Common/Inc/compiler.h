/*
 * compiler.h
 *
 *  Created on: Mar 20, 2024
 *      Author: VHEMaster
 */

#ifndef COMMON_INC_COMPILER_H_
#define COMMON_INC_COMPILER_H_

#include "main.h"
#include "bool.h"
#include <stdalign.h>

#define CACHE_LINE_SIZE   (32u)
#ifdef CORE_CM7
#if __SCB_DCACHE_LINE_SIZE != CACHE_LINE_SIZE
#error "Cache line size mismatch"
#endif
#endif /* CORE_CM7 */

#define STATIC_ASSERT   _Static_assert

#define OFFSETOF(TYPE, ELEMENT) ((size_t)&(((TYPE *)0)->ELEMENT))
#define ITEMSOF(ARRAY) (sizeof((ARRAY)) / sizeof((ARRAY)[0]))

#ifndef MIN
#define MIN(a,b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a,b) ((a) > (b) ? (a) : (b))
#endif

#define CLAMP(val,min,max)       (MAX((min), MIN((max), (val))))

#define MINF(a,b)                 __builtin_fminf((a),(b))
#define MAXF(a,b)                 __builtin_fmaxf((a),(b))
#define CLAMPF(val,min,max)       (MAXF((min), MINF((max), (val))))
#define BLEND(l, r, a)            blendf((l),(r),(a))
#define LROUNDF(val)              __builtin_lroundf((val))
#define FMAF(x,y,z)               __builtin_fmaf((x),(y),(z))

#define ALIGNOF(x)                alignof(x)
#define ALIGNED(x)                __attribute__((aligned(x)))
#define ALIGNMENT_CACHE           (CACHE_LINE_SIZE)
#define ALIGNED_CACHE             ALIGNED(ALIGNMENT_CACHE)
#ifdef CORE_CM7
#define RAM_SECTION               __attribute__((section(".data.data_d1")))
#define BSS_SECTION               __attribute__((section(".bss.ram_d1")))
#define BUFFER_DMA                __attribute__((section(".bss.dma_d1")))
#define ITCM_FUNC                 __attribute__((section(".itcm_func")))
#else /* CORE_CM7 */
#define RAM_SECTION
#define BSS_SECTION
#define BUFFER_DMA
#define ITCM_FUNC
#endif
#define RAM_D3_SECTION            __attribute__((section(".commbss")))
#define SHARED_SECTION            __attribute__((section(".sharedbss")))
#define SHARED_SECTION_EX(s)      __attribute__((section(".sharedbss." s)))

#define STATIC_INLINE             __attribute__((always_inline)) static inline
#define INLINE                    __attribute__((always_inline)) inline
#define OPTIMIZE(flag)            __attribute__((optimize(flag)))
#define OPTIMIZE_FAST             OPTIMIZE("Ofast")
#define OPTIMIZE_SIZE             OPTIMIZE("Os")
#define OPTIMIZE_DEBUG            OPTIMIZE("Og")
#define OPTIMIZE_NONE             OPTIMIZE("O0")
#define IS_DEBUGGER_ATTACHED()    ((DBGMCU->CR & 0x07) > 0)
#define BREAKPOINT(x)             { if(IS_DEBUGGER_ATTACHED()) __BKPT((x)); }
#define PARITY_ODD_CHECK(value)   __builtin_parity((value))
#define POSITION_VAL(VAL)         (__CLZ(__RBIT(VAL)))

#define BREAK_IF_ACTION(condition, action)              { if((condition)) { {action;} break; } }
#define BREAK_IF(condition)                             { if((condition)) { break; } }
#define RETURN_IF_ACTION(condition, errcode, action)    { if((condition)) { {action;} return (errcode); } }
#define RETURN_IF(condition, errcode)                   { if((condition)) { return (errcode); } }
#define CONTINUE_IF(condition)                          { if((condition)) { continue; } }

#define ATOMIC_EXCHANGE_ACQUIRE(var, val)   (__atomic_exchange_n(&(var), (val), __ATOMIC_ACQUIRE))
#define ATOMIC_EXCHANGE_RELEASE(var, val)   (__atomic_exchange_n(&(var), (val), __ATOMIC_RELEASE))
#define ATOMIC_STORE(var, val)              (__atomic_store_n(&(var), (val), __ATOMIC_RELEASE))
#define ATOMIC_STORE_RELAXED(var, val)      (__atomic_store_n(&(var), (val), __ATOMIC_RELAXED))
#define ATOMIC_PRE_INCREMENT(var, val)      (__atomic_add_fetch(&(var), (val), __ATOMIC_SEQ_CST))
#define ATOMIC_POST_INCREMENT(var, val)     (__atomic_fetch_add(&(var), (val), __ATOMIC_SEQ_CST))
#define ATOMIC_LOAD(var)                    (__atomic_load_n(&(var), __ATOMIC_ACQUIRE))
#define ATOMIC_LOAD_RELAXED(var)            (__atomic_load_n(&(var), __ATOMIC_RELAXED))
#define ATOMIC_FENCE()                      (__atomic_thread_fence(__ATOMIC_ACQUIRE))

#define ATOMIC_STORE_ANY(var, val)          (__atomic_store(&(var), &(val), __ATOMIC_RELEASE))
#define ATOMIC_LOAD_ANY(var, val)           (__atomic_load(&(var), &(val), __ATOMIC_ACQUIRE))

#define ATOMIC_LOCK_TYPE            bool
#define ATOMIC_TRY_LOCK(var)        (ATOMIC_EXCHANGE_ACQUIRE((var), true) == false)
#define ATOMIC_TRY_RELEASE(var)     (ATOMIC_EXCHANGE_RELEASE((var), false) == true)
#define ATOMIC_RELEASE(var)         (ATOMIC_STORE((var), false))
#define ATOMIC_ISLOCKED(var)        (ATOMIC_LOAD_RELAXED((var)) == true)

#undef HAS_BIT
#undef SET_BIT
#undef RESET_BIT

#define HAS_BIT(field, bit)       (((field) & (bit)) == (bit))
#define SET_BIT(field, bit)       ((field) |= (bit))
#define RESET_BIT(field, bit)     ((field) &= ~(bit))

STATIC_INLINE float blendf(float l, float r, float a)
{
    return __builtin_fmaf(a, r - l, l);
}

#if __CORTEX_M == (7) && defined(CORE_CM7)
OPTIMIZE_FAST
STATIC_INLINE void CacheInvalidate(const void * buffer, uint32_t size)
{
  uintptr_t address = (uintptr_t)buffer;
  uintptr_t aligned_address = address & ~(uintptr_t)(ALIGNMENT_CACHE - 1u);

  uint32_t aligned_size = size + (uint32_t)(address - aligned_address);

  SCB_InvalidateDCache_by_Addr((uint32_t *)aligned_address, aligned_size);
}

OPTIMIZE_FAST
STATIC_INLINE void CacheClean(const void * buffer, uint32_t size)
{
  uintptr_t address = (uintptr_t)buffer;
  uintptr_t aligned_address = address & ~(uintptr_t)(ALIGNMENT_CACHE - 1u);

  uint32_t aligned_size = size + (uint32_t)(address - aligned_address);

  SCB_CleanDCache_by_Addr((uint32_t *)aligned_address, aligned_size);
}
#endif

OPTIMIZE_FAST
STATIC_INLINE uint32_t EnterCritical(void)
{
  uint32_t prim = __get_PRIMASK();

  __disable_irq();

  return prim;
}

OPTIMIZE_FAST
STATIC_INLINE void ExitCritical(uint32_t prim)
{
  if(!prim) {
    __enable_irq();
  }
}

STATIC_INLINE uint32_t GetUsedToRead(uint32_t size, uint32_t read, uint32_t write)
{
  if (write >= read) {
    return write - read;
  } else {
    return size - (read - write);
  }
}

STATIC_INLINE uint32_t GetFreeToWrite(uint32_t size, uint32_t read, uint32_t write)
{
  uint32_t used = GetUsedToRead(size, read, write);

  return size - used - 1;
}


#endif /* COMMON_INC_COMPILER_H_ */
