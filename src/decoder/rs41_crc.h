#pragma once

#include <stddef.h>
#include <stdint.h>

// CRC16-CCITT (poly 0x1021, init 0xFFFF) as used by RS41 frame blocks.
uint16_t rs41Crc16(const uint8_t* data, size_t length);

// Checks a block laid out as [id][length][data...][crc lo][crc hi].
// availableLength stops a corrupt length byte reading past the frame.
bool rs41CheckBlockCrc(const uint8_t* block, size_t availableLength);
