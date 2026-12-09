/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Assembly of a sub-GHz frequency-hopping network: radios, the tree of access point,
 * relays and remotes, layer-2 routes, the channel plan and the hop sequence.
 *
 * The helper holds no topology of its own. It validates what it is given and refuses a
 * configuration it cannot build.
 */

#ifndef SUBGHZ_FHSS_HELPER_H
#define SUBGHZ_FHSS_HELPER_H

#include "ns3/net-device-container.h"
#include "ns3/node-container.h"
#include "ns3/spectrum-channel.h"
#include "ns3/subghz-fhss-link-model.h"
#include "ns3/subghz-fhss-net-device.h"

#include <map>
#include <string>
#include <vector>

namespace ns3
{

/** \ingroup subghz-fhss  One radio of the network: name, role and parent ("-" for the AP). */
struct SubGhzFhssNodeSpec
{
    std::string name;
    SubGhzFhssRole role;
    std::string parent;
};

/**
 * \ingroup subghz-fhss
 *
 * Builds a network over nodes already created, in the order given.
 *
 * Random streams are fixed so that the same seed and run number reproduce a trace: the
 * frame-error stream and each radio's forwarding-delay stream are offset from a base that
 * the caller sets per network.
 */
class SubGhzFhssHelper
{
  public:
    /** Base added to stream numbers, so networks in one scenario do not share draws. */
    void SetStreamBase(int64_t base);

    /** Spectrum channel every network in the scenario shares. */
    void SetSpectrumChannel(Ptr<SpectrumChannel> channel);

    /** Channel plan: lower edge, spacing, channel count and occupied bandwidth. */
    void SetChannelPlan(double lowerEdgeHz,
                        double spacingHz,
                        uint32_t channels,
                        double occupiedBandwidthHz);

    NetDeviceContainer Install(NodeContainer nodes,
                               const SubGhzFhssLinkModel& model,
                               const std::vector<SubGhzFhssNodeSpec>& radios);

    const std::vector<Ptr<SubGhzFhssNetDevice>>& GetDevices() const;

    /** Index of a radio by name; aborts if unknown. */
    std::size_t IndexOf(const std::string& name) const;

  private:
    int64_t m_streamBase{0};
    Ptr<SpectrumChannel> m_channel;
    double m_lowerEdgeHz{0};
    double m_spacingHz{0};
    uint32_t m_channels{0};
    double m_occupiedBandwidthHz{0};
    std::vector<Ptr<SubGhzFhssNetDevice>> m_devices;
    std::map<std::string, std::size_t> m_index;
};

} // namespace ns3

#endif /* SUBGHZ_FHSS_HELPER_H */
