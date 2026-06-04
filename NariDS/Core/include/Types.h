#pragma once
#include <cstdint>
#include <cstddef>

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef int8_t   s8;
typedef int16_t  s16;
typedef int32_t  s32;
typedef int64_t  s64;
typedef float    f32;
typedef double   f64;

#define NDS_SCREEN_WIDTH   256
#define NDS_SCREEN_HEIGHT  192
#define NDS_CPU_FREQ       33513982   // ARM9 frequency
#define NDS_ARM7_FREQ      16756991   // ARM7 frequency
#define NDS_FPS            60
#define NDS_CYCLES_PER_FRAME (NDS_CPU_FREQ / NDS_FPS)

// NDS Button bits
#define NDS_BTN_A       (1 << 0)
#define NDS_BTN_B       (1 << 1)
#define NDS_BTN_SELECT  (1 << 2)
#define NDS_BTN_START   (1 << 3)
#define NDS_BTN_RIGHT   (1 << 4)
#define NDS_BTN_LEFT    (1 << 5)
#define NDS_BTN_UP      (1 << 6)
#define NDS_BTN_DOWN    (1 << 7)
#define NDS_BTN_R       (1 << 8)
#define NDS_BTN_L       (1 << 9)
#define NDS_BTN_X       (1 << 10)
#define NDS_BTN_Y       (1 << 11)
