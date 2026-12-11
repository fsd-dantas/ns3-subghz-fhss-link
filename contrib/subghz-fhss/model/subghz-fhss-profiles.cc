/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "subghz-fhss-profiles.h"

#include "ns3/abort.h"

#include <algorithm>
#include <set>
#include <sstream>

namespace ns3
{

namespace
{

/** Reports a value that parsed but cannot hold. */
bool
Reject(std::string* error, const std::string& tableId, const std::string& what)
{
    if (error)
    {
        *error = "table " + tableId + ": " + what;
    }
    return false;
}

} // namespace

bool
SubGhzFhssRadioProfile::TryFromTable(const SubGhzFhssParameterTable& table,
                                     SubGhzFhssRadioProfile* out,
                                     std::string* error)
{
    static const std::set<std::string> known = {
        "modem_rate_bps",
        "rx_sensitivity_dbm",
        "tx_power_dbm",
        "noise_figure_db",
        "frame_error_at_sensitivity",
        "frame_error_slope_db",
        "required_sinr_db",
        "phy_overhead",
        "ack",
        "mac_overhead_bytes",
    };

    if (!table.TryRequireKind("radio", error) || !table.TryRequireKnownNames(known, error))
    {
        return false;
    }

    SubGhzFhssRadioProfile p;
    p.tableId = table.Id();

    if (!table.TryDouble("modem_rate_bps", &p.modemRateBps, error) ||
        !table.TryDouble("rx_sensitivity_dbm", &p.rxSensitivityDbm, error) ||
        !table.TryDouble("tx_power_dbm", &p.txPowerDbm, error) ||
        !table.TryDoubleOr("noise_figure_db", 0.0, &p.noiseFigureDb, error) ||
        !table.TryDouble("frame_error_at_sensitivity", &p.frameErrorAtSensitivity, error) ||
        !table.TryDouble("frame_error_slope_db", &p.frameErrorSlopeDb, error) ||
        !table.TryDoubleOr("required_sinr_db", 0.0, &p.requiredSinrDb, error) ||
        !table.TryTime("phy_overhead", &p.phyOverhead, error) ||
        !table.TryTime("ack", &p.ack, error) ||
        !table.TryUint("mac_overhead_bytes", &p.macOverheadBytes, error))
    {
        return false;
    }

    if (p.modemRateBps <= 0)
    {
        return Reject(error, p.tableId, "`modem_rate_bps` must be positive");
    }
    if (p.frameErrorAtSensitivity < 0 || p.frameErrorAtSensitivity > 1)
    {
        return Reject(error, p.tableId, "`frame_error_at_sensitivity` must lie in [0, 1]");
    }
    if (p.frameErrorSlopeDb <= 0)
    {
        return Reject(error,
                      p.tableId,
                      "`frame_error_slope_db` must be positive; a zero-width transition is a "
                      "step, which no receiver has");
    }
    if (p.noiseFigureDb < 0)
    {
        return Reject(error, p.tableId, "`noise_figure_db` must not be negative");
    }
    if (p.phyOverhead.IsStrictlyNegative() || p.ack.IsStrictlyNegative())
    {
        return Reject(error, p.tableId, "frame timing must not be negative");
    }
    if (!table.InEnvelope("modem_rate_bps", p.modemRateBps))
    {
        const auto bounds = table.Envelope("modem_rate_bps");
        std::ostringstream os;
        os << "`modem_rate_bps` is " << p.modemRateBps << ", outside its declared envelope ["
           << bounds.first << ", " << bounds.second << "]";
        return Reject(error, p.tableId, os.str());
    }

    *out = p;
    return true;
}

SubGhzFhssRadioProfile
SubGhzFhssRadioProfile::FromTable(const SubGhzFhssParameterTable& table)
{
    SubGhzFhssRadioProfile p;
    std::string error;
    NS_ABORT_MSG_UNLESS(TryFromTable(table, &p, &error), error);
    return p;
}

bool
SubGhzFhssMacProfile::TryFromTable(const SubGhzFhssParameterTable& table,
                                   SubGhzFhssMacProfile* out,
                                   std::string* error)
{
    static const std::set<std::string> known = {
        "medium_access",
        "max_attempts",
        "queue_packets",
        "fifo_arbitration",
        "fragment_threshold_bytes",
        "stale_timeout",
        "concatenation_queue",
        "concatenation_max_bytes",
        "concatenation_subheader_bytes",
        "relay_delay_min",
        "relay_delay_max",
        "relay_slotted",
        "relay_slot_offsets",
    };

    if (!table.TryRequireKind("mac", error) || !table.TryRequireKnownNames(known, error))
    {
        return false;
    }

    SubGhzFhssMacProfile p;
    p.tableId = table.Id();

    if (!table.TryTime("medium_access", &p.mediumAccess, error) ||
        !table.TryUint("max_attempts", &p.maxAttempts, error) ||
        !table.TryUint("queue_packets", &p.queuePackets, error) ||
        !table.TryBoolOr("fifo_arbitration", false, &p.fifoArbitration, error) ||
        !table.TryUint("fragment_threshold_bytes", &p.fragmentThresholdBytes, error) ||
        !table.TryTimeOr("stale_timeout", Time(), &p.staleTimeout, error) ||
        !table.TryUintOr("concatenation_queue", 1, &p.concatenationQueue, error) ||
        !table.TryUintOr("concatenation_max_bytes", 0, &p.concatenationMaxBytes, error) ||
        !table.TryUintOr("concatenation_subheader_bytes",
                         0,
                         &p.concatenationSubheaderBytes,
                         error) ||
        !table.TryTimeOr("relay_delay_min", Time(), &p.relayDelayMin, error) ||
        !table.TryTimeOr("relay_delay_max", Time(), &p.relayDelayMax, error) ||
        !table.TryBoolOr("relay_slotted", false, &p.relaySlotted, error))
    {
        return false;
    }
    if (table.Has("relay_slot_offsets") &&
        !table.TryTimeList("relay_slot_offsets", &p.relaySlotOffsets, error))
    {
        return false;
    }

    if (p.mediumAccess.IsStrictlyNegative())
    {
        return Reject(error, p.tableId, "`medium_access` must not be negative");
    }
    if (p.maxAttempts < 1)
    {
        return Reject(error, p.tableId, "`max_attempts` must be at least 1");
    }
    if (p.queuePackets < 1)
    {
        return Reject(error, p.tableId, "`queue_packets` must be at least 1");
    }
    if (p.fragmentThresholdBytes < 1)
    {
        return Reject(error, p.tableId, "`fragment_threshold_bytes` must be at least 1");
    }
    if (p.concatenationQueue < 1)
    {
        return Reject(error,
                      p.tableId,
                      "`concatenation_queue` must be at least 1; write 1 to disable "
                      "concatenation");
    }
    if (p.concatenationQueue > 1 && p.concatenationMaxBytes == 0)
    {
        return Reject(error,
                      p.tableId,
                      "`concatenation_queue` is above 1 but `concatenation_max_bytes` is 0, so "
                      "no batch could ever be formed");
    }
    if (p.relayDelayMin.IsStrictlyNegative() || p.relayDelayMax < p.relayDelayMin)
    {
        return Reject(error,
                      p.tableId,
                      "`relay_delay_min` and `relay_delay_max` are not an interval");
    }
    if (p.relaySlotted && p.relaySlotOffsets.empty())
    {
        return Reject(error,
                      p.tableId,
                      "`relay_slotted` is true but `relay_slot_offsets` is empty, so no level "
                      "would ever have an opportunity");
    }

    *out = p;
    return true;
}

SubGhzFhssMacProfile
SubGhzFhssMacProfile::FromTable(const SubGhzFhssParameterTable& table)
{
    SubGhzFhssMacProfile p;
    std::string error;
    NS_ABORT_MSG_UNLESS(TryFromTable(table, &p, &error), error);
    return p;
}

bool
SubGhzFhssScheduleProfile::TryFromTable(const SubGhzFhssParameterTable& table,
                                        SubGhzFhssScheduleProfile* out,
                                        std::string* error)
{
    static const std::set<std::string> known = {
        "channel_lower_edge_hz",
        "channel_spacing_hz",
        "channel_count",
        "occupied_bandwidth_hz",
        "hop_set",
        "excluded_channels",
        "dwell",
        "dwell_phase",
        "synthesiser_guard",
    };

    if (!table.TryRequireKind("schedule", error) || !table.TryRequireKnownNames(known, error))
    {
        return false;
    }

    SubGhzFhssScheduleProfile p;
    p.tableId = table.Id();

    if (!table.TryDouble("channel_lower_edge_hz", &p.channelLowerEdgeHz, error) ||
        !table.TryDouble("channel_spacing_hz", &p.channelSpacingHz, error) ||
        !table.TryUint("channel_count", &p.channelCount, error) ||
        !table.TryDouble("occupied_bandwidth_hz", &p.occupiedBandwidthHz, error) ||
        !table.TryUintList("hop_set", &p.hopSet, error) ||
        !table.TryTime("dwell", &p.dwell, error) ||
        !table.TryTimeOr("dwell_phase", Time(), &p.dwellPhase, error) ||
        !table.TryTimeOr("synthesiser_guard", Time(), &p.synthesiserGuard, error))
    {
        return false;
    }
    if (table.Has("excluded_channels") &&
        !table.TryUintList("excluded_channels", &p.excludedChannels, error))
    {
        return false;
    }

    if (p.channelLowerEdgeHz <= 0)
    {
        return Reject(error, p.tableId, "`channel_lower_edge_hz` must be positive");
    }
    if (p.channelSpacingHz <= 0)
    {
        return Reject(error, p.tableId, "`channel_spacing_hz` must be positive");
    }
    if (p.channelCount < 1)
    {
        return Reject(error, p.tableId, "`channel_count` must be at least 1");
    }
    if (p.occupiedBandwidthHz <= 0)
    {
        return Reject(error, p.tableId, "`occupied_bandwidth_hz` must be positive");
    }
    if (p.hopSet.empty())
    {
        return Reject(error, p.tableId, "`hop_set` must name at least one channel");
    }
    for (const uint32_t channel : p.hopSet)
    {
        if (channel >= p.channelCount)
        {
            std::ostringstream os;
            os << "`hop_set` names channel " << channel << ", but the plan has " << p.channelCount
               << " channels (0 to " << p.channelCount - 1 << ")";
            return Reject(error, p.tableId, os.str());
        }
    }
    const std::set<uint32_t> excluded(p.excludedChannels.begin(), p.excludedChannels.end());
    for (const uint32_t channel : p.hopSet)
    {
        if (excluded.count(channel))
        {
            std::ostringstream os;
            os << "channel " << channel << " is both in `hop_set` and in `excluded_channels`";
            return Reject(error, p.tableId, os.str());
        }
    }
    if (!p.dwell.IsStrictlyPositive())
    {
        return Reject(error, p.tableId, "`dwell` must be strictly positive");
    }
    if (p.dwellPhase.IsStrictlyNegative() || p.dwellPhase >= p.dwell)
    {
        return Reject(error, p.tableId, "`dwell_phase` must lie in [0, dwell)");
    }
    if (p.synthesiserGuard.IsStrictlyNegative() || p.synthesiserGuard >= p.dwell)
    {
        return Reject(error,
                      p.tableId,
                      "`synthesiser_guard` must be shorter than `dwell`, or no frame could "
                      "ever start");
    }

    *out = p;
    return true;
}

SubGhzFhssScheduleProfile
SubGhzFhssScheduleProfile::FromTable(const SubGhzFhssParameterTable& table)
{
    SubGhzFhssScheduleProfile p;
    std::string error;
    NS_ABORT_MSG_UNLESS(TryFromTable(table, &p, &error), error);
    return p;
}

} // namespace ns3
