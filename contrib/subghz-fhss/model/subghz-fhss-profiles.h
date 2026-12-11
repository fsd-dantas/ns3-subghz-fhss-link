/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * The three kinds of parameter table that describe behaviour, as opposed to shape.
 *
 * They are separate because their scopes are separate. A radio profile belongs to a class
 * of device, and a scenario may hold several; a medium-access profile belongs to a
 * configuration of the access layer; a schedule profile belongs to a network's channel
 * plan and hopping. One flat table cannot describe two unlike radios in one scenario,
 * which is the whole reason for the split.
 *
 * Each type refuses a table of the wrong kind, a parameter it does not implement, and a
 * value that cannot hold — and returns the reason rather than aborting, so that the
 * refusal can be asserted in a test.
 */

#ifndef SUBGHZ_FHSS_PROFILES_H
#define SUBGHZ_FHSS_PROFILES_H

#include "subghz-fhss-parameter-table.h"

#include "ns3/nstime.h"

#include <cstdint>
#include <string>
#include <vector>

namespace ns3
{

/**
 * \ingroup subghz-fhss
 *
 * One class of radio: what it transmits, what it can hear, and what a frame costs it.
 */
struct SubGhzFhssRadioProfile
{
    std::string tableId; //!< Table these values came from; travels with every result

    double modemRateBps{0};            //!< Rate at the declared operating point
    double rxSensitivityDbm{0};        //!< Level at which the declared frame error holds
    double txPowerDbm{0};              //!< Conducted transmit power
    double noiseFigureDb{0};           //!< Receiver noise figure
    double frameErrorAtSensitivity{0}; //!< Frame error rate at zero margin
    double frameErrorSlopeDb{0};       //!< Width of the logistic transition, in dB
    double requiredSinrDb{0};          //!< Threshold applied when interference is present

    Time phyOverhead;             //!< Preamble and synchronisation per frame
    Time ack;                     //!< Acknowledgement, charged on failure as well
    uint32_t macOverheadBytes{0}; //!< Header and trailer bytes per frame

    static bool TryFromTable(const SubGhzFhssParameterTable& table,
                             SubGhzFhssRadioProfile* out,
                             std::string* error);
    static SubGhzFhssRadioProfile FromTable(const SubGhzFhssParameterTable& table);
};

/**
 * \ingroup subghz-fhss
 *
 * The access layer: what reaching the medium costs, and what happens to packets waiting.
 */
struct SubGhzFhssMacProfile
{
    std::string tableId;

    Time mediumAccess;                  //!< Coordinated access delay charged per frame
    uint32_t maxAttempts{1};            //!< Attempts per frame, including the first
    uint32_t queuePackets{1};           //!< Drop-tail depth, in packets
    bool fifoArbitration{false};        //!< True: serve the queue strictly in order
    uint32_t fragmentThresholdBytes{0}; //!< Above this a frame is counted and dropped
    Time staleTimeout;                  //!< Zero disables discard by waiting time

    uint32_t concatenationQueue{1}; //!< 1 disables concatenation
    uint32_t concatenationMaxBytes{0};
    uint32_t concatenationSubheaderBytes{0};

    Time relayDelayMin;
    Time relayDelayMax;
    bool relaySlotted{false}; //!< True: forward in the level's own opportunity
    std::vector<Time> relaySlotOffsets;

    static bool TryFromTable(const SubGhzFhssParameterTable& table,
                             SubGhzFhssMacProfile* out,
                             std::string* error);
    static SubGhzFhssMacProfile FromTable(const SubGhzFhssParameterTable& table);
};

/**
 * \ingroup subghz-fhss
 *
 * A network's channel plan and the schedule it traverses.
 */
struct SubGhzFhssScheduleProfile
{
    std::string tableId;

    double channelLowerEdgeHz{0}; //!< Lower edge of the first channel
    double channelSpacingHz{0};
    uint32_t channelCount{0};
    double occupiedBandwidthHz{0}; //!< Occupied bandwidth of one transmission

    std::vector<uint32_t> hopSet;           //!< Channel indices, in hopping order
    std::vector<uint32_t> excludedChannels; //!< Channels withheld from the plan
    Time dwell;                             //!< Residence time on one channel
    Time dwellPhase;                        //!< Phase of dwell boundaries at time zero
    Time synthesiserGuard;                  //!< Dead time opening each dwell

    static bool TryFromTable(const SubGhzFhssParameterTable& table,
                             SubGhzFhssScheduleProfile* out,
                             std::string* error);
    static SubGhzFhssScheduleProfile FromTable(const SubGhzFhssParameterTable& table);
};

} // namespace ns3

#endif /* SUBGHZ_FHSS_PROFILES_H */
