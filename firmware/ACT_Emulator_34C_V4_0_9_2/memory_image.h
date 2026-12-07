#pragma once
#include <stddef.h>
#include <stdint.h>
struct MemoryImage { uint32_t magic,version,seq; uint8_t cpu[offsetof(act_reg_t,rom)]; int16_t ramAddr; uint8_t ram[sizeof(act_reg->ram)]; uint32_t crc; };
