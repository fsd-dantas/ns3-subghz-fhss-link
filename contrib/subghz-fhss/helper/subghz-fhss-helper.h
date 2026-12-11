/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Assembly of a scenario from a descriptor and the tables it names.
 *
 * The helper holds no shape of its own. It is given a validated descriptor, the profiles
 * the descriptor refers to by name, and the medium every network shares; it builds devices
 * and forwarding from those, and refuses a combination it cannot build.
 */

#ifndef SUBGHZ_FHSS_HELPER_H
#define SUBGHZ_FHSS_HELPER_H

#include "ns3/net-device-container.h"
#include "ns3/node-container.h"
#include "ns3/spectrum-channel.h"
#include "ns3/subghz-fhss-net-device.h"
#include "ns3/subghz-fhss-profiles.h"
#include "ns3/subghz-fhss-topology.h"

#include <map>
#include <string>
#include <vector>

namespace ns3
{

/**
 * \ingroup subghz-fhss
 *
 * The tables a descriptor names, resolved to the profiles themselves.
 *
 * Keyed by table identifier, because that is what a descriptor cites and what a result
 * must record: a run whose output names the shape and every table behind it can be
 * defended a year later, and one that does not cannot.
 */
struct SubGhzFhssTableSet
{
    std::map<std::string, SubGhzFhssRadioProfile> radios; //!< By device class
    std::map<std::string, SubGhzFhssScheduleProfile> schedules;
    SubGhzFhssMacProfile mac;
};

/**
 * \ingroup subghz-fhss
 *
 * Builds the devices of a descriptor over nodes already created.
 *
 * Random streams are fixed so that a seed and a run number reproduce a trace: each network
 * holds a stream base, and each device derives its streams from it, so that adding a
 * network or a device does not perturb the draws of those already there.
 */
class SubGhzFhssHelper
{
  public:
    /** Base added to stream numbers, so that networks do not share draws. */
    void SetStreamBase(int64_t base);

    /** The medium every network of the scenario shares. */
    void SetSpectrumChannel(Ptr<SpectrumChannel> channel);

    /**
     * Builds every device of \p descriptor, in the order the descriptor declared them.
     *
     * \param nodes one node per device, in the same order
     * \param descriptor the shape, already validated
     * \param tables the profiles the descriptor names
     * \return the devices created
     */
    NetDeviceContainer Install(NodeContainer nodes,
                               const SubGhzFhssTopologyDescriptor& descriptor,
                               const SubGhzFhssTableSet& tables);

    const std::vector<Ptr<SubGhzFhssNetDevice>>& GetDevices() const;

    /** Index of a device by its descriptor identifier; aborts if unknown. */
    std::size_t IndexOf(const std::string& id) const;

  private:
    int64_t m_streamBase{0};
    Ptr<SpectrumChannel> m_channel;
    std::vector<Ptr<SubGhzFhssNetDevice>> m_devices;
    std::map<std::string, std::size_t> m_index;
};

} // namespace ns3

#endif /* SUBGHZ_FHSS_HELPER_H */
