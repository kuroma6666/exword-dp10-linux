/* SPDX-License-Identifier: MIT */
#include <dp10/gate.h>

const struct dp10_ver dp10_ver_table[] = {
    {DP10_VER_CY761, 0x8C52F250u, 0x8C5AB4C0u, {0x8C527F9Cu, 0x8C528018u, 0x8C527E18u, 0x8C527F42u}},
};

#define DP10_VER_COUNT ((dp10_u32)(sizeof(dp10_ver_table) / sizeof(dp10_ver_table[0])))

dp10_u32 dp10_find_version(const struct dp10_identity *id) {
    dp10_u32 i;
    if (id->service_table_read == 0u) {
        return DP10_VER_NOT_FOUND;
    }
    for (i = 0u; i < DP10_VER_COUNT; i++) {
        const struct dp10_ver *e = &dp10_ver_table[i];
        if (id->dispatcher == e->dispatcher && id->service_table == e->service_table && id->service_table_head[0] == e->service_table_head[0] &&
            id->service_table_head[1] == e->service_table_head[1] && id->service_table_head[2] == e->service_table_head[2] &&
            id->service_table_head[3] == e->service_table_head[3]) {
            return i;
        }
    }
    return DP10_VER_NOT_FOUND;
}

int dp10_read_dispatcher(struct dp10_identity *id) {
    dp10_u32 w[4];
    dp10_u32 i;
    id->dispatcher = dp10_read_dispatcher_entry();
    if (dp10_is_accepted_ram_addr(id->dispatcher) == 0) {
        return 0;
    }
    for (i = 0u; i < 4u; i++) {
        w[i] = dp10_read32(id->dispatcher + 4u * i);
    }
    if (w[0] != DP10_DISPATCHER_PROLOGUE_W0 || w[1] != DP10_DISPATCHER_PROLOGUE_W1 || w[2] != DP10_DISPATCHER_PROLOGUE_W2) {
        return 0;
    }
    id->prologue[0] = w[0];
    id->prologue[1] = w[1];
    id->prologue[2] = w[2];
    id->service_table = w[3];
    return 1;
}

void dp10_read_service_table_head(struct dp10_identity *id) {
    dp10_u32 i;
    if (dp10_is_accepted_ram_addr(id->service_table) != 0) {
        id->service_table_read = 1u;
        for (i = 0u; i < 4u; i++) {
            id->service_table_head[i] = dp10_read32(id->service_table + 4u * i);
        }
    }
}

void dp10_read_fw_header(struct dp10_fw_header *h, dp10_u32 ptr_addr) {
    dp10_u32 i;
    h->ptr = dp10_read32(ptr_addr);
    h->read = 0u;
    for (i = 0u; i < 3u; i++) {
        h->sig[i] = 0u;
    }
    h->model = 0u;
    h->id_head = 0u;
    h->id_tail = 0u;
    h->date_bcd = 0u;
    h->time_bcd = 0u;
    h->sum = 0u;
    if (dp10_is_accepted_ram_addr(h->ptr) != 0) {
        h->read = 1u;
        for (i = 0u; i < 3u; i++) {
            h->sig[i] = dp10_read32(h->ptr + 4u * i);
        }
        h->model = dp10_read32(h->ptr + DP10_FW_HEADER_MODEL_OFFSET);
        h->id_head = dp10_read32(h->ptr + DP10_FW_HEADER_ID_HEAD_OFFSET);
        h->id_tail = dp10_read32(h->ptr + DP10_FW_HEADER_ID_TAIL_OFFSET);
        h->date_bcd = dp10_read32(h->ptr + DP10_FW_HEADER_DATE_OFFSET);
        h->time_bcd = dp10_read32(h->ptr + DP10_FW_HEADER_TIME_OFFSET);
        h->sum = dp10_read32(h->ptr + DP10_FW_HEADER_SUM_OFFSET);
    }
}

dp10_u32 dp10_read_identity(struct dp10_identity *id, struct dp10_fw_headers *fw) {
    id->service_table_read = 0u;
    if (dp10_read_dispatcher(id) == 0) {
        return DP10_GATE_NOT_DP10;
    }
    dp10_read_service_table_head(id);
    dp10_read_fw_header(&fw->a, DP10_FW_HEADER_A_PTR_ADDR);
    dp10_read_fw_header(&fw->b, DP10_FW_HEADER_B_PTR_ADDR);
    return DP10_GATE_OK;
}
