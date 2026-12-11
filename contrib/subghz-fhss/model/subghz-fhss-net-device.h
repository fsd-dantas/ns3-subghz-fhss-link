/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Medium access and queueing of a sub-GHz frequency-hopping radio.
 *
 * Holds the drop-tail queue, concatenation, per-hop automatic repeat request, discard by
 * waiting time, and layer-2 store-and-forward relaying. The PHY decides whether a frame
 * survives the air; this class decides what goes on the air and what happens when it
 * does not arrive.
 */

#ifndef SUBGHZ_FHSS_NET_DEVICE_H
#define SUBGHZ_FHSS_NET_DEVICE_H

#include "subghz-fhss-spectrum-phy.h"
#include "subghz-fhss-topology.h"

#include "ns3/mac48-address.h"
#include "ns3/net-device.h"
#include "ns3/node.h"
#include "ns3/traced-callback.h"

#include <deque>
#include <map>
#include <string>
#include <vector>

namespace ns3
{

class SubGhzFhssNetDevice;

/** \ingroup subghz-fhss  A queued frame with its next hop and attempts already spent. */
struct SubGhzFhssFrame
{
    Ptr<Packet> packet;
    Mac48Address src;
    Mac48Address dst;
    uint16_t protocol{0};
    Ptr<SubGhzFhssNetDevice> nextHop;
    uint32_t attempts{0};
    Time enqueuedAt;
};

/** \ingroup subghz-fhss  Per-radio counters, exported by the scenario. */
struct SubGhzFhssRadioStats
{
    uint64_t attempts{0};
    uint64_t delivered{0};
    uint64_t retries{0};
    uint64_t attemptDrops{0};
    uint64_t queueDrops{0};
    uint64_t routeDrops{0};
    uint64_t staleDrops{0};
    uint64_t oversizeDrops{0};
    uint64_t concatenated{0};
    uint64_t forwarded{0};
    uint64_t maxQueue{0};
    Time airtime;
};

/**
 * \ingroup subghz-fhss
 * One radio: access point, relay or remote.
 */
class SubGhzFhssNetDevice : public NetDevice
{
  public:
    static TypeId GetTypeId();

    /** Signature of the "Drop" trace source: radio name and reason. */
    typedef void (*DropTracedCallback)(const std::string& radio, const std::string& reason);

    // NetDevice
    void SetIfIndex(const uint32_t index) override;
    uint32_t GetIfIndex() const override;
    Ptr<Channel> GetChannel() const override;
    void SetAddress(Address address) override;
    Address GetAddress() const override;
    bool SetMtu(const uint16_t mtu) override;
    uint16_t GetMtu() const override;
    bool IsLinkUp() const override;
    void AddLinkChangeCallback(Callback<void> callback) override;
    bool IsBroadcast() const override;
    Address GetBroadcast() const override;
    bool IsMulticast() const override;
    Address GetMulticast(Ipv4Address multicastGroup) const override;
    Address GetMulticast(Ipv6Address addr) const override;
    bool IsBridge() const override;
    bool IsPointToPoint() const override;
    bool Send(Ptr<Packet> packet, const Address& dest, uint16_t protocolNumber) override;
    bool SendFrom(Ptr<Packet> packet,
                  const Address& source,
                  const Address& dest,
                  uint16_t protocolNumber) override;
    Ptr<Node> GetNode() const override;
    void SetNode(Ptr<Node> node) override;
    bool NeedsArp() const override;
    void SetReceiveCallback(ReceiveCallback cb) override;
    void SetPromiscReceiveCallback(PromiscReceiveCallback cb) override;
    bool SupportsSendFrom() const override;

    // Model
    void Setup(const std::string& name, SubGhzFhssRole role, Ptr<SubGhzFhssSpectrumPhy> phy);
    void SetParent(Ptr<SubGhzFhssNetDevice> parent);
    void AddChild(Ptr<SubGhzFhssNetDevice> child);
    void AddRoute(Mac48Address dst, Ptr<SubGhzFhssNetDevice> via);
    Ptr<SubGhzFhssNetDevice> GetParent() const;

    const std::string& Name() const;
    SubGhzFhssRole GetRole() const;

    /** Level of a relay in the chain; 1 is a child of the access point, 0 for others. */
    void SetRelayLevel(uint32_t level);
    uint32_t GetRelayLevel() const;

    /**
     * Gates delivery to the node's stack. Closed, a frame addressed to this radio is
     * discarded and counted; relaying continues. Open by default.
     */
    void SetDeliverUp(bool enable);

    SubGhzFhssRadioStats& Stats();

  protected:
    void DoDispose() override;

  private:
    bool Enqueue(SubGhzFhssFrame frame);
    void PurgeStale();
    uint32_t FormBatch();
    void Deliver(SubGhzFhssFrame frame, Ptr<SubGhzFhssNetDevice> from);
    void Forward(SubGhzFhssFrame frame, Ptr<SubGhzFhssNetDevice> from);
    void Up(const SubGhzFhssFrame& frame);
    void Drop(const std::string& reason);
    Ptr<SubGhzFhssNetDevice> NextHop(Mac48Address dst) const;

    std::string m_name;
    SubGhzFhssRole m_role{SubGhzFhssRole::ENDPOINT};
    uint32_t m_relayLevel{0};
    bool m_deliverUp{true};
    Ptr<SubGhzFhssSpectrumPhy> m_phy;
    Ptr<Node> m_node;
    Ptr<SubGhzFhssNetDevice> m_parent;
    std::vector<Ptr<SubGhzFhssNetDevice>> m_children;
    std::map<Mac48Address, Ptr<SubGhzFhssNetDevice>> m_routes;
    std::deque<SubGhzFhssFrame> m_queue;
    uint32_t m_batch{0};
    Mac48Address m_address;
    uint32_t m_ifIndex{0};
    uint16_t m_mtu{1500};
    ReceiveCallback m_rx;
    PromiscReceiveCallback m_promisc;
    SubGhzFhssRadioStats m_stats;
    TracedCallback<const std::string&, const std::string&> m_dropTrace;
};

} // namespace ns3

#endif /* SUBGHZ_FHSS_NET_DEVICE_H */
