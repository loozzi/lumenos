/*
 * SPDX-License-Identifier: Apache-2.0
 *
 * 中文：S31 BQ27220 电量计只读快照（平均电流、剩余/充满时间、容量、健康度、循环、温度）与
 * 充电输入状态。只读寄存器，不写电量计或充电器。
 *
 * English: read-only S31 BQ27220 gauge snapshot (average current, time to empty/full,
 * capacities, health, cycles, temperature) plus charger input state. Registers are only
 * read; nothing is written to the gauge or charger.
 *
 * 冻结：不得写 BQ27220 数据存储或 CX25601N 充电参数。
 * Frozen: never write BQ27220 data memory or CX25601N charge parameters.
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
/// BQ27220 TimeToEmpty/TimeToFull 的“无效/不在放电或充电”值。/ BQ27220 "not available" time value.
#define METALIO_GAUGE_TIME_NONE 65535u
/// BatteryStatus FC（充满）位。/ BatteryStatus FC (full charge) bit.
#define METALIO_GAUGE_STATUS_FC 0x0200u
/// BatteryStatus DSG（放电）位。/ BatteryStatus DSG (discharging) bit.
#define METALIO_GAUGE_STATUS_DSG 0x0001u

typedef struct {
    uint32_t seq;            ///< 每次成功采样加一 / Incremented on every successful sample
    bool valid;              ///< 本次核心字段有效 / Core fields valid in this sample
    bool health_valid;       ///< 健康度/循环/设计容量有效 / Health, cycles and design capacity valid
    bool plugged;            ///< 充电器报告有外部输入 / Charger reports an external input
    bool full;               ///< 已插电且电量计报告充满 / Plugged and the gauge reports full charge
    uint16_t status;         ///< BatteryStatus 原值 / Raw BatteryStatus
    int16_t average_ma;      ///< AverageCurrent，放电为负 / AverageCurrent, negative while discharging
    uint16_t time_to_empty;  ///< 分钟，METALIO_GAUGE_TIME_NONE 为无 / Minutes, METALIO_GAUGE_TIME_NONE when absent
    uint16_t time_to_full;   ///< 分钟，METALIO_GAUGE_TIME_NONE 为无 / Minutes, METALIO_GAUGE_TIME_NONE when absent
    uint16_t remaining_mah;  ///< RemainingCapacity
    uint16_t full_mah;       ///< FullChargeCapacity
    uint16_t design_mah;     ///< DesignCapacity
    uint16_t cycles;         ///< CycleCount
    uint8_t health_percent;  ///< StateOfHealth，0–100 / StateOfHealth, 0-100
    int16_t temp_decic;      ///< 温度，0.1°C / Temperature in 0.1 °C
} metalio_gauge_t;

/// 复制最近一次快照；尚无有效采样时返回 false。/ Copy the latest snapshot; false before any valid sample.
bool metalio_gauge_get(metalio_gauge_t *out);

#ifdef __cplusplus
}
#endif
