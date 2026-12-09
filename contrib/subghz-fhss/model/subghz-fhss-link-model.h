/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Parameters of the sub-GHz frequency-hopping link model.
 *
 * Values arrive from a versioned parameter table, never from this source. The struct
 * carries them; it does not choose them, and it holds no topology.
 */

#ifndef SUBGHZ_FHSS_LINK_MODEL_H
#define SUBGHZ_FHSS_LINK_MODEL_H

#include "ns3/nstime.h"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace ns3
{

/**
 * \ingroup subghz-fhss
 *
 * Role of a radio in the network: access point coordinating the medium, store-and-forward
 * relay, or remote endpoint.
 */
enum class SubGhzFhssRole
{
    AccessPoint,
    Relay,
    Remote
};

/**
 * \ingroup subghz-fhss
 * Converts "AP", "RELAY" or "REMOTE" to a role; aborts on any other value.
 */
SubGhzFhssRole SubGhzFhssRoleFromString(const std::string& s);

/**
 * \ingroup subghz-fhss
 *
 * Parameters of one link model table, identified by its `link_model_id`.
 *
 * Each field corresponds to a table entry that declares its own provenance
 * (`datasheet`, `profile`, `nominal` or `calibrated`) and the validity envelope over
 * which it was established. Provenance and envelope are checked by the loader, not
 * stored here.
 */
struct SubGhzFhssLinkModel
{
    /** Identifier of the table these values came from; travels with every result. */
    std::string linkModelId;

    // --- Modem and receiver ---
    double rateBps{0};         //!< Modem rate at the declared operating point
    double sensitivityDbm{0};  //!< Receiver sensitivity at that rate
    double txPowerDbm{0};      //!< Conducted transmit power

    // --- Frame timing ---
    Time mediumAccess;         //!< Coordinated access delay charged per frame
    Time phyOverhead;          //!< Preamble and synchronisation per frame
    Time ack;                  //!< Acknowledgement, charged on failure as well
    uint32_t macOverheadBytes{0};

    // --- Hopping ---
    Time dwell;                //!< Residence time on one channel
    Time dwellPhase;           //!< Phase of dwell boundaries relative to time zero
    Time synthesiserGuard;     //!< Dead time at the start of each dwell
    std::vector<uint32_t> hopSet; //!< Channel indices, in hopping order
    std::vector<uint32_t> excludedChannels; //!< Channels withheld from the hop set

    // --- Error model ---
    double frameErrorAtSensitivity{0}; //!< Frame error rate at zero margin
    double frameErrorSlopeDb{0};       //!< Width of the logistic transition, in dB
    double requiredSinrDb{0};          //!< Threshold used when interference is present

    // --- Automatic repeat request and queueing ---
    uint32_t maxAttempts{0};
    uint32_t queuePackets{0};
    bool fifoArbitration{false};
    uint32_t fragmentThresholdBytes{0};
    Time staleTimeout;                 //!< Zero disables discard by waiting time

    // --- Concatenation ---
    uint32_t concatenationQueue{1};    //!< 1 disables concatenation
    uint32_t concatenationMaxBytes{0};
    uint32_t concatenationSubheaderBytes{0};

    // --- Store-and-forward relaying ---
    Time relayDelayMin;
    Time relayDelayMax;
    bool relaySlotted{false};          //!< True: forward in the level's own opportunity
    std::vector<Time> relaySlotOffsets;

    /**
     * Builds a model from the key/value pairs of a parameter table.
     *
     * An unknown key aborts: the module refuses a parameter it does not implement, so
     * that a table written for a later version cannot be silently half-applied. Optional
     * parameters, when absent, disable their mechanism.
     *
     * \param params key/value pairs from the table
     * \return the populated model
     */
    static SubGhzFhssLinkModel FromParameters(const std::map<std::string, std::string>& params);
};

} // namespace ns3

#endif /* SUBGHZ_FHSS_LINK_MODEL_H */
