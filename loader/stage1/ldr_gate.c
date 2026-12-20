/* SPDX-License-Identifier: MIT */
#include "ldr_gate.h"

static const struct ldr_ver ldr_ver_table[] = {
    {LDR_VER_CY761,
     DP10_VER_CY761,
     LDR_CY761_FW_A_MODEL, LDR_CY761_FW_A_ID_HEAD, LDR_CY761_FW_A_ID_TAIL, LDR_ID_TAIL_FIRST_BYTE_MASK, LDR_CY761_FW_A_SUM,
     LDR_CY761_FW_B_MODEL, LDR_CY761_FW_B_ID_HEAD, LDR_CY761_FW_B_ID_TAIL, LDR_ID_TAIL_FIRST_BYTE_MASK, LDR_CY761_FW_B_DATE_BCD, LDR_CY761_FW_B_TIME_BCD, LDR_CY761_FW_B_SUM,
     LDR_CY761_VRAM_P2,
     LDR_CY761_R4_LO, LDR_CY761_R4_HI,
     LDR_CY761_KERN_P1, LDR_CY761_KERN_SIZE,
     LDR_CY761_R1_LO, LDR_CY761_R1_SIZE,
     OS_SERVICE_FILE_OPEN, OS_SERVICE_FILE_CLOSE, OS_SERVICE_FILE_SIZE, OS_SERVICE_FILE_READ, OS_SERVICE_REFRESH_RECT,
     "CY761: R4 placement observed by write/readback test; static safety not established"},
    {LDR_VER_CY762,
     DP10_VER_CY761,
     LDR_CY762_FW_A_MODEL, LDR_CY762_FW_A_ID_HEAD, LDR_CY762_FW_A_ID_TAIL, LDR_ID_TAIL_FIRST_BYTE_MASK, LDR_CY762_FW_A_SUM,
     LDR_CY762_FW_B_MODEL, LDR_CY762_FW_B_ID_HEAD, LDR_CY762_FW_B_ID_TAIL, LDR_ID_TAIL_FIRST_BYTE_MASK, LDR_CY762_FW_B_DATE_BCD, LDR_CY762_FW_B_TIME_BCD, LDR_CY762_FW_B_SUM,
     LDR_CY762_VRAM_P2,
     LDR_CY762_R4_LO, LDR_CY762_R4_HI,
     LDR_CY762_KERN_P1, LDR_CY762_KERN_SIZE,
     LDR_CY762_R1_LO, LDR_CY762_R1_SIZE,
     OS_SERVICE_FILE_OPEN, OS_SERVICE_FILE_CLOSE, OS_SERVICE_FILE_SIZE, OS_SERVICE_FILE_READ, OS_SERVICE_REFRESH_RECT,
     "CY762: same R4 range as CY761"},
};

#define LDR_VER_TABLE_COUNT ((dp10_u32)(sizeof(ldr_ver_table) / sizeof(ldr_ver_table[0])))
_Static_assert(LDR_VER_TABLE_COUNT == LDR_VER_COUNT, "ldr_ver_table の行数と LDR_VER_COUNT");

const struct ldr_ver *ldr_gate(dp10_u32 *status, struct dp10_identity *id, struct dp10_fw_headers *fw) {
    dp10_u32 os;
    dp10_u32 i;
    if (dp10_read_identity(id, fw) != DP10_GATE_OK) {
        *status = DP10_GATE_NOT_DP10;
        return 0;
    }
    *status = DP10_GATE_UNKNOWN_VERSION;
    os = dp10_find_version(id);
    if (os == DP10_VER_NOT_FOUND) {
        return 0;
    }
    if (fw->a.read == 0u || fw->b.read == 0u) {
        return 0;
    }
    if (fw->a.sig[0] != DP10_FW_SIG_W0 || fw->a.sig[1] != DP10_FW_SIG_W1 || fw->a.sig[2] != DP10_FW_SIG_W2_A) {
        return 0;
    }
    if (fw->b.sig[0] != DP10_FW_SIG_W0 || fw->b.sig[1] != DP10_FW_SIG_W1 || fw->b.sig[2] != DP10_FW_SIG_W2_B) {
        return 0;
    }
    for (i = 0u; i < LDR_VER_TABLE_COUNT; i++) {
        const struct ldr_ver *e = &ldr_ver_table[i];
        if (e->os_ver_id != dp10_ver_table[os].id) {
            continue;
        }
        if (fw->a.model == e->fw_a_model && fw->a.id_head == e->fw_a_id_head && (fw->a.id_tail & e->fw_a_id_tail_mask) == e->fw_a_id_tail &&
            fw->a.sum == e->fw_a_sum && fw->b.model == e->fw_b_model && fw->b.id_head == e->fw_b_id_head &&
            (fw->b.id_tail & e->fw_b_id_tail_mask) == e->fw_b_id_tail && fw->b.date_bcd == e->fw_b_date_bcd &&
            fw->b.time_bcd == e->fw_b_time_bcd && fw->b.sum == e->fw_b_sum) {
            *status = DP10_GATE_OK;
            return e;
        }
    }
    return 0;
}
