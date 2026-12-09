/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Channel schedule of a frequency-hopping network.
 *
 * This is the part of the model that a wideband capture measures directly: which channel
 * the network occupies at a given instant, how long it stays, and in what order the set
 * is traversed. Keeping it in its own class means the schedule can be replaced by a
 * measured sequence without touching the PHY or the MAC.
 */

#ifndef FHSS_HOP_SEQUENCE_H
#define FHSS_HOP_SEQUENCE_H

#include "ns3/nstime.h"
#include "ns3/object.h"

#include <cstdint>
#include <vector>

namespace ns3
{

/**
 * \ingroup subghz-fhss
 *
 * Maps simulation time to an occupied channel.
 *
 * The sequence is a list of channel indices traversed in order, one per dwell. Two
 * networks sharing a band are given different sequences; whether and when they collide
 * is then a property of the schedules rather than an assumption of the model.
 */
class FhssHopSequence : public Object
{
  public:
    static TypeId GetTypeId();

    /**
     * \param hopSet channel indices in hopping order
     * \param dwell residence time on one channel
     * \param phase offset of dwell boundaries from time zero, in [0, dwell)
     */
    void Configure(const std::vector<uint32_t>& hopSet, Time dwell, Time phase);

    /** Channel occupied at \p t. */
    uint32_t ChannelAt(Time t) const;

    /** Index of the dwell containing \p t. */
    int64_t DwellIndexAt(Time t) const;

    /** Start of the dwell containing \p t. */
    Time DwellStartAt(Time t) const;

    /** Time from \p t until the next dwell boundary. */
    Time TimeToNextDwell(Time t) const;

    /**
     * Whether a frame of \p duration started at \p t would stay inside one dwell,
     * accounting for the synthesiser guard at the start of each dwell.
     */
    bool FitsInDwell(Time t, Time duration, Time guard) const;

    Time GetDwell() const;
    std::size_t GetSetSize() const;

  private:
    std::vector<uint32_t> m_hopSet;
    Time m_dwell;
    Time m_phase;
};

} // namespace ns3

#endif /* FHSS_HOP_SEQUENCE_H */
