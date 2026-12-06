/* SPDX-License-Identifier: MIT */
#ifndef LDR_REASON_H
#define LDR_REASON_H

/* main() と kimg_load() が返す理由コード */
enum ldr_reason {
    LDR_INITIAL_CALL = -1,
    LDR_PAYLOAD_TOO_BIG = -2,
    LDR_UNREACHABLE = -3,
    LDR_NO_KIMG = -4,
    LDR_RAM_BAD = -5,
    LDR_OPEN_FAILED = -6,
    LDR_SIZE_BAD = -7,
    LDR_READ_FAILED = -8,
    LDR_HEADER_BAD = -9,
    LDR_NOT_DP10 = -10,
    LDR_UNKNOWN_FW = -12
};

#endif
