/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "subghz-fhss-level-source.h"

#include "ns3/abort.h"
#include "ns3/log.h"

#include <sstream>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("SubGhzFhssLevelSource");

NS_OBJECT_ENSURE_REGISTERED(SubGhzFhssLevelSource);
NS_OBJECT_ENSURE_REGISTERED(SubGhzFhssTabulatedLevelSource);
NS_OBJECT_ENSURE_REGISTERED(SubGhzFhssPropagationLevelSource);

TypeId
SubGhzFhssLevelSource::GetTypeId()
{
    static TypeId tid =
        TypeId("ns3::SubGhzFhssLevelSource").SetParent<Object>().SetGroupName("SubGhzFhss");
    return tid;
}

// ---------------------------------------------------------------------------- tabulated

TypeId
SubGhzFhssTabulatedLevelSource::GetTypeId()
{
    static TypeId tid = TypeId("ns3::SubGhzFhssTabulatedLevelSource")
                            .SetParent<SubGhzFhssLevelSource>()
                            .SetGroupName("SubGhzFhss");
    return tid;
}

SubGhzFhssTabulatedLevelSource::SubGhzFhssTabulatedLevelSource(
    const SubGhzFhssLinkTable& table,
    const std::map<std::string, double>& txPowerDbm)
    : m_table(table),
      m_txPowerDbm(txPowerDbm)
{
    if (m_table.Quantity() == SubGhzFhssLinkQuantity::RX_LEVEL_DBM)
    {
        // Converting a receive level to a loss needs the power that produced it. Checking
        // here rather than at the first query means a scenario fails while it is being
        // built, not part-way through a campaign.
        for (const std::string& device : m_table.Devices())
        {
            NS_ABORT_MSG_IF(m_txPowerDbm.count(device) == 0,
                            "link table " << m_table.Id() << " states receive levels, so the "
                                          << "transmit power of `" << device
                                          << "` is needed to convert them to loss");
        }
    }
}

double
SubGhzFhssTabulatedLevelSource::LossDb(const std::string& from,
                                       const std::string& to,
                                       uint32_t channel,
                                       Time when) const
{
    // A table is one value per ordered pair: it does not vary with either.
    (void)channel;
    (void)when;

    NS_ABORT_MSG_UNLESS(m_table.Has(from, to),
                        "link table " << m_table.Id() << " holds no level for `" << from << "` to `"
                                      << to << "`");
    const double value = m_table.Value(from, to);
    if (m_table.Quantity() == SubGhzFhssLinkQuantity::LOSS_DB)
    {
        return value;
    }
    // Receive level: loss is what the transmitter put in less what the receiver saw.
    return m_txPowerDbm.at(from) - value;
}

bool
SubGhzFhssTabulatedLevelSource::Has(const std::string& from, const std::string& to) const
{
    return m_table.Has(from, to);
}

std::string
SubGhzFhssTabulatedLevelSource::Describe() const
{
    std::ostringstream os;
    os << "tabulated from link table " << m_table.Id() << " ("
       << (m_table.Quantity() == SubGhzFhssLinkQuantity::LOSS_DB ? "loss_db" : "rx_level_dbm")
       << ", " << m_table.Size() << " entries); constant in channel and time";
    return os.str();
}

// -------------------------------------------------------------------------- propagation

TypeId
SubGhzFhssPropagationLevelSource::GetTypeId()
{
    static TypeId tid = TypeId("ns3::SubGhzFhssPropagationLevelSource")
                            .SetParent<SubGhzFhssLevelSource>()
                            .SetGroupName("SubGhzFhss");
    return tid;
}

SubGhzFhssPropagationLevelSource::SubGhzFhssPropagationLevelSource(
    Ptr<PropagationLossModel> loss,
    const std::map<std::string, Ptr<MobilityModel>>& mobility,
    const std::string& modelName)
    : m_loss(loss),
      m_mobility(mobility),
      m_modelName(modelName)
{
    NS_ABORT_MSG_IF(m_loss == nullptr, "a propagation level source needs a loss model");
    for (const auto& entry : m_mobility)
    {
        NS_ABORT_MSG_IF(entry.second == nullptr,
                        "device `" << entry.first << "` has no mobility model, so it has no "
                                   << "position for the loss model to use");
    }
}

double
SubGhzFhssPropagationLevelSource::LossDb(const std::string& from,
                                         const std::string& to,
                                         uint32_t channel,
                                         Time when) const
{
    // This backend answers for the present. The channel is accepted because the interface
    // carries it, and ignored because the loss models used here are frequency-flat; a
    // frequency-selective backend is what that argument exists for.
    (void)channel;
    (void)when;

    const auto a = m_mobility.find(from);
    const auto b = m_mobility.find(to);
    NS_ABORT_MSG_IF(a == m_mobility.end(), "no position for device `" << from << "`");
    NS_ABORT_MSG_IF(b == m_mobility.end(), "no position for device `" << to << "`");

    // Loss is what a transmitter of 0 dBm loses on the way: the model returns the level
    // that arrives, so the loss is its negative.
    return -m_loss->CalcRxPower(0.0, a->second, b->second);
}

bool
SubGhzFhssPropagationLevelSource::Has(const std::string& from, const std::string& to) const
{
    return m_mobility.count(from) != 0 && m_mobility.count(to) != 0 && from != to;
}

std::string
SubGhzFhssPropagationLevelSource::Describe() const
{
    std::ostringstream os;
    os << "computed from positions by " << m_modelName << " over " << m_mobility.size()
       << " devices; predicted, not measured";
    return os.str();
}

} // namespace ns3
