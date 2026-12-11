#include "rs41_fec.h"

#include <string.h>

extern "C" {
#include <rs1729_fec.h>
}

// An RS41 frame carries two interleaved RS(255,231) codewords. Their parity
// sits at frame[8..31] and frame[32..55]; the data bytes from frame[56]
// alternate between the two. Unused data positions are shortened (zero).
namespace {
constexpr int CODEWORD_LENGTH = 255;
constexpr int PARITY_LENGTH = 24;
constexpr int DATA_BYTES_PER_CODEWORD = 132;
constexpr int PARITY_START = 8;
constexpr int DATA_START = 56;

bool fecReady = false;

void extractCodeword(const uint8_t frame[320], int lane, uint8_t codeword[CODEWORD_LENGTH]) {
    memset(codeword, 0, CODEWORD_LENGTH);

    for (int i = 0; i < PARITY_LENGTH; ++i) {
        codeword[i] = frame[PARITY_START + lane * PARITY_LENGTH + i];
    }
    for (int i = 0; i < DATA_BYTES_PER_CODEWORD; ++i) {
        codeword[PARITY_LENGTH + i] = frame[DATA_START + 2 * i + lane];
    }
}

void storeCodeword(uint8_t frame[320], int lane, const uint8_t codeword[CODEWORD_LENGTH]) {
    for (int i = 0; i < PARITY_LENGTH; ++i) {
        frame[PARITY_START + lane * PARITY_LENGTH + i] = codeword[i];
    }
    for (int i = 0; i < DATA_BYTES_PER_CODEWORD; ++i) {
        frame[DATA_START + 2 * i + lane] = codeword[PARITY_LENGTH + i];
    }
}
}

Rs41FecResult rs41CorrectFrame(uint8_t frame[320]) {
    Rs41FecResult result;

    if (!fecReady) {
        if (rs1729_rs41_fec_init() != 0) {
            return result;
        }
        fecReady = true;
    }

    uint8_t codewords[2][CODEWORD_LENGTH];
    int corrected[2];

    for (int lane = 0; lane < 2; ++lane) {
        extractCodeword(frame, lane, codewords[lane]);
        corrected[lane] = rs1729_rs41_fec_decode(codewords[lane]);
        if (corrected[lane] < 0) {
            return result;
        }
    }

    for (int lane = 0; lane < 2; ++lane) {
        storeCodeword(frame, lane, codewords[lane]);
    }

    result.success = true;
    result.correctedBytes = static_cast<uint8_t>(corrected[0] + corrected[1]);
    return result;
}
