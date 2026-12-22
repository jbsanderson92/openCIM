/*
 * open_cim.h — Clean-room Saab 9-3 (9440) C99 protocol reference header (openCIM)
 * Mapped out at 3 AM so these cars stay on the road. Every donation helps! 😂
 * Tip jar: https://www.paypal.com/donate/?business=KK8LANY5RT7ZC&no_recurring=0&item_name=to+support+more+3AM+projects&currency_code=USD
 * SPDX-License-Identifier: MIT
 */

#ifndef OPEN_CIM_H
#define OPEN_CIM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CIM_IBUS_DIAG_RX_ID       0x241u
#define CIM_IBUS_DIAG_TX_ID       0x641u
#define CIM_IBUS_UUDT_TX_ID       0x541u

#define CIM_PBUS_DIAG_RX_ID       0x245u
#define CIM_PBUS_DIAG_TX_ID       0x645u
#define CIM_PBUS_UUDT_TX_ID       0x545u

#define CIM_PBUS_SAS_ID           0x130u
#define CIM_PBUS_IGN_ROLL_ID      0x140u
#define CIM_PBUS_CRUISE_ID        0x2B0u
#define CIM_PBUS_SENTRONIC_ID     0x2F0u
#define CIM_IBUS_IGN_MASTER_ID    0x060u
#define CIM_IBUS_POWERTRAIN_ID    0x108u
#define CIM_IBUS_STALKS_ID        0x290u

#define CIM_FLASH_APP_BASE        0x0D0000u
#define CIM_FLASH_APP_SIZE        0x02BE00u
#define CIM_LOADER_RAM_BASE       0x0C0000u
#define CIM_LOADER_SIZE_BYTES     867u
#define CIM_SPS_CHUNK_BYTES       256u
#define CIM_SEC_ALGO_ID           0x0365u

#define CIM_93LC66A_SIZE_BYTES    512u
#define CIM_93LC66A_LOGICAL_BLKS  16u
#define CIM_93LC66A_PHYS_COPIES   24u
#define CIM_RMBA23_SAFE_CHUNK     16u

static inline uint16_t crc16_mcrf4xx(const uint8_t *data, size_t len) {
    uint16_t crc = 0xFFFFu;
    for (size_t i = 0u; i < len; ++i) {
        crc ^= (uint16_t)data[i];
        for (uint8_t bit = 0u; bit < 8u; ++bit) {
            if ((crc & 0x0001u) != 0u) {
                crc = (uint16_t)((crc >> 1) ^ 0x8408u);
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}

static inline bool cim_verify_93lc66_copy_le(const uint8_t *copy_bytes, size_t payload_len) {
    if (!copy_bytes) return false;
    const uint16_t calc = crc16_mcrf4xx(copy_bytes, payload_len);
    const uint16_t stored_le = (uint16_t)((uint16_t)copy_bytes[payload_len] |
                                          ((uint16_t)copy_bytes[payload_len + 1u] << 8));
    return calc == stored_le;
}

static inline void cim_swap_93lc66_words16(uint8_t *buf, size_t len) {
    if (!buf) return;
    for (size_t i = 0u; (i + 1u) < len; i += 2u) {
        const uint8_t tmp = buf[i];
        buf[i] = buf[i + 1u];
        buf[i + 1u] = tmp;
    }
}

static inline void cim_build_rmba23_req(uint8_t can_sf[8], uint32_t addr24, uint8_t len_max_16) {
    if (len_max_16 > CIM_RMBA23_SAFE_CHUNK) len_max_16 = CIM_RMBA23_SAFE_CHUNK;
    can_sf[0] = 0x06u;
    can_sf[1] = 0x23u;
    can_sf[2] = (uint8_t)((addr24 >> 16) & 0xFFu);
    can_sf[3] = (uint8_t)((addr24 >> 8) & 0xFFu);
    can_sf[4] = (uint8_t)(addr24 & 0xFFu);
    can_sf[5] = 0x00u;
    can_sf[6] = len_max_16;
    can_sf[7] = 0x00u;
}

#ifdef __cplusplus
}
#endif

#endif /* OPEN_CIM_H */
