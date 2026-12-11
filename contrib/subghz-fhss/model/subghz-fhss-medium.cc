/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "subghz-fhss-medium.h"

#include "ns3/abort.h"
#include "ns3/log.h"
#include "ns3/simulator.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("SubGhzFhssMedium");

NS_OBJECT_ENSURE_REGISTERED(SubGhzFhssMedium);

namespace
{

double
DbmToWatt(double dbm)
{
    return std::pow(10.0, (dbm - 30.0) / 10.0);
}

double
WattToDbm(double watt)
{
    return 10.0 * std::log10(watt) + 30.0;
}

} // namespace

TypeId
SubGhzFhssMedium::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::SubGhzFhssMedium").SetParent<Object>().SetGroupName("SubGhzFhss");
    return tid;
}

void
SubGhzFhssMedium::SetLevelSource(Ptr<SubGhzFhssLevelSource> levels)
{
    NS_ABORT_MSG_IF(levels == nullptr, "a medium needs a level source");
    m_levels = levels;
}

void
SubGhzFhssMedium::SetNoiseFloorDbm(double noiseFloorDbm)
{
    m_noiseFloorDbm = noiseFloorDbm;
    m_noiseFloorSet = true;
}

void
SubGhzFhssMedium::Attach(const std::string& device,
                         Callback<uint32_t, Time> listeningChannel,
                         Callback<void, SubGhzFhssReception> receive)
{
    NS_ABORT_MSG_IF(device.empty(), "a device attaches under a name");
    NS_ABORT_MSG_IF(m_attached.count(device) != 0,
                    "device `" << device << "` is already attached to this medium");
    NS_ABORT_MSG_IF(listeningChannel.IsNull(),
                    "device `" << device << "` must say which channel it listens on");
    NS_ABORT_MSG_IF(receive.IsNull(), "device `" << device << "` must be able to receive");
    m_attached[device] = Attachment{listeningChannel, receive};
}

void
SubGhzFhssMedium::Send(const std::string& from,
                       Ptr<const Packet> packet,
                       double txPowerDbm,
                       uint32_t channel,
                       Time duration)
{
    NS_ABORT_MSG_IF(m_levels == nullptr, "no level source: call SetLevelSource first");
    NS_ABORT_MSG_UNLESS(m_noiseFloorSet, "no noise floor: call SetNoiseFloorDbm first");
    NS_ABORT_MSG_IF(m_attached.count(from) == 0,
                    "device `" << from << "` transmitted without being attached");
    NS_ABORT_MSG_UNLESS(duration > Time(), "a transmission occupies the air for some time");

    Forget();

    Transmission tx;
    tx.id = m_nextId++;
    tx.from = from;
    tx.packet = packet;
    tx.txPowerDbm = txPowerDbm;
    tx.channel = channel;
    tx.start = Simulator::Now();
    tx.end = tx.start + duration;
    m_transmissions.push_back(tx);

    NS_LOG_LOGIC("tx " << tx.id << " from " << from << " on channel " << channel << " until "
                       << tx.end.As(Time::MS));
    Simulator::Schedule(duration, &SubGhzFhssMedium::Deliver, this, tx.id);
}

void
SubGhzFhssMedium::Deliver(uint64_t id)
{
    const auto found = std::find_if(m_transmissions.begin(),
                                    m_transmissions.end(),
                                    [id](const Transmission& t) { return t.id == id; });
    NS_ABORT_MSG_IF(found == m_transmissions.end(),
                    "transmission " << id << " was forgotten before it was delivered");

    // Taken by value, and not by reference into the vector: a receiver may transmit the
    // moment it receives — an acknowledgement does exactly that — and that call appends to
    // m_transmissions, which can reallocate. A reference or an iterator held across the
    // delivery loop would dangle on the frame that triggered the reply.
    const Transmission victim = *found;

    for (const auto& entry : m_attached)
    {
        const std::string& device = entry.first;
        if (device == victim.from)
        {
            continue;
        }
        // Tuning is read at the start of the frame: a frame is required to fit inside one
        // dwell, so a receiver that was listening when it began is still listening when it
        // ends. The schedule layer is what enforces that, and this is where it would show
        // if it stopped holding.
        if (entry.second.listeningChannel(victim.start) != victim.channel)
        {
            continue;
        }
        if (!m_levels->Has(victim.from, device))
        {
            // No level for the pair: the two cannot hear one another at all. This is a
            // property of the scenario, not a failure.
            continue;
        }

        SubGhzFhssReception reception;
        reception.packet = victim.packet;
        reception.from = victim.from;
        reception.channel = victim.channel;
        reception.start = victim.start;
        reception.duration = victim.end - victim.start;
        reception.signalDbm =
            victim.txPowerDbm - m_levels->LossDb(victim.from, device, victim.channel, victim.start);
        reception.interferenceAndNoiseDbm = WattToDbm(InterferenceAndNoiseWatt(victim, device));
        entry.second.receive(reception);
    }

    // Re-found rather than remembered, for the same reason.
    const auto still = std::find_if(m_transmissions.begin(),
                                    m_transmissions.end(),
                                    [id](const Transmission& t) { return t.id == id; });
    if (still != m_transmissions.end())
    {
        still->delivered = true;
    }
    Forget();
}

double
SubGhzFhssMedium::InterferenceAndNoiseWatt(const Transmission& victim,
                                           const std::string& device) const
{
    double watt = DbmToWatt(m_noiseFloorDbm);
    const double span = (victim.end - victim.start).GetDouble();

    for (const Transmission& other : m_transmissions)
    {
        if (other.id == victim.id)
        {
            continue;
        }
        if (other.from == device)
        {
            // A device does not interfere with its own reception here. Not being able to
            // receive while transmitting is half duplex, which is a property of the radio
            // and is decided in the physical layer, not in the air.
            continue;
        }
        const Time overlapStart = std::max(other.start, victim.start);
        const Time overlapEnd = std::min(other.end, victim.end);
        if (overlapEnd <= overlapStart)
        {
            continue;
        }
        if (!m_levels->Has(other.from, device))
        {
            continue;
        }
        // Three independent weights, and the abstraction under test is only the third.
        // A frame overlapped for half its length by an interferer carries half that
        // interferer's power, averaged over the frame, because the error curve is applied
        // to the frame as a whole.
        const double inTime = (overlapEnd - overlapStart).GetDouble() / span;
        const double received = DbmToWatt(
            other.txPowerDbm - m_levels->LossDb(other.from, device, other.channel, overlapStart));
        watt += received * inTime * OverlapFraction(victim.channel, other.channel);
    }
    return watt;
}

void
SubGhzFhssMedium::Forget()
{
    // A record is still needed while any undelivered transmission could have overlapped
    // it, which is to say while one exists that began no later than the record's end.
    // Pruning on "ended before now" instead would drop an early interferer before the
    // long frame it interfered with had been delivered, and that frame would come out
    // cleaner than it was.
    Time earliest = Time::Max();
    for (const Transmission& tx : m_transmissions)
    {
        if (!tx.delivered)
        {
            earliest = std::min(earliest, tx.start);
        }
    }

    const auto gone = std::remove_if(
        m_transmissions.begin(),
        m_transmissions.end(),
        [earliest](const Transmission& tx) { return tx.delivered && tx.end <= earliest; });
    m_transmissions.erase(gone, m_transmissions.end());
}

void
SubGhzFhssMedium::DoDispose()
{
    m_attached.clear();
    m_transmissions.clear();
    m_levels = nullptr;
    Object::DoDispose();
}

} // namespace ns3
