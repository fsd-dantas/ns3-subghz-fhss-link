/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "fhss-hop-sequence.h"

#include "ns3/abort.h"
#include "ns3/log.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("FhssHopSequence");
NS_OBJECT_ENSURE_REGISTERED(FhssHopSequence);

TypeId
FhssHopSequence::GetTypeId()
{
    static TypeId tid = TypeId("ns3::FhssHopSequence")
                            .SetParent<Object>()
                            .SetGroupName("SubGhzFhss")
                            .AddConstructor<FhssHopSequence>();
    return tid;
}

void
FhssHopSequence::Configure(const std::vector<uint32_t>& hopSet, Time dwell, Time phase)
{
    NS_ABORT_MSG_IF(hopSet.empty(), "A hop sequence needs at least one channel");
    NS_ABORT_MSG_UNLESS(dwell.IsStrictlyPositive(), "Dwell must be strictly positive");
    NS_ABORT_MSG_IF(phase.IsStrictlyNegative() || phase >= dwell, "Phase must lie in [0, dwell)");
    m_hopSet = hopSet;
    m_dwell = dwell;
    m_phase = phase;
}

int64_t
FhssHopSequence::DwellIndexAt(Time t) const
{
    const int64_t dw = m_dwell.GetNanoSeconds();
    const int64_t shifted = t.GetNanoSeconds() - m_phase.GetNanoSeconds();
    // Floor division, so that an instant before the phase offset lands in dwell -1.
    return (shifted >= 0) ? shifted / dw : -(((-shifted) + dw - 1) / dw);
}

Time
FhssHopSequence::DwellStartAt(Time t) const
{
    return NanoSeconds(DwellIndexAt(t) * m_dwell.GetNanoSeconds() + m_phase.GetNanoSeconds());
}

uint32_t
FhssHopSequence::ChannelAt(Time t) const
{
    const int64_t n = static_cast<int64_t>(m_hopSet.size());
    const int64_t i = DwellIndexAt(t);
    return m_hopSet[static_cast<std::size_t>(((i % n) + n) % n)];
}

Time
FhssHopSequence::TimeToNextDwell(Time t) const
{
    return DwellStartAt(t) + m_dwell - t;
}

bool
FhssHopSequence::FitsInDwell(Time t, Time duration, Time guard) const
{
    const Time start = DwellStartAt(t);
    return t >= start + guard && t + duration <= start + m_dwell;
}

Time
FhssHopSequence::GetDwell() const
{
    return m_dwell;
}

std::size_t
FhssHopSequence::GetSetSize() const
{
    return m_hopSet.size();
}

} // namespace ns3
