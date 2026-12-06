/* SPDX-License-Identifier: MIT */
    .section .rodata
    .align 2
    .global _stage_start, _stage_end, _payload_start, _payload_end
_stage_start:
    .incbin STAGE_BIN
_stage_end:
    .align 2
_payload_start:
    .incbin PAYLOAD_BIN
_payload_end:
    .align 2
