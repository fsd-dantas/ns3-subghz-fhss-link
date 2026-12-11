/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Where receive levels come from.
 *
 * One interface, asked for the loss between two devices **on a channel, at an instant**.
 * Both arguments are in the signature from the first implementation even though the
 * backends written here use neither: frequency-selective fading and mobility are what they
 * are for, and adding an argument once every caller exists is a change to every caller.
 *
 * Two backends, and the difference between them is the difference between reproducing a
 * link that exists and predicting one that does not:
 *
 *   - tabulated — levels measured on hardware, read from a link table. Only pairs the
 *     table holds can be asked about.
 *   - propagation — levels computed from positions by an ns-3 loss model. Any pair of
 *     placed devices can be asked about, so a shape nobody has built is runnable.
 *
 * Which one produced a result is not a detail of the run: a number computed from a
 * propagation model is a prediction, and a number read from a measurement is not, and the
 * two must not be confused in a figure. Every source therefore describes itself for the
 * record.
 */

#ifndef SUBGHZ_FHSS_LEVEL_SOURCE_H
#define SUBGHZ_FHSS_LEVEL_SOURCE_H

#include "subghz-fhss-link-table.h"

#include "ns3/mobility-model.h"
#include "ns3/nstime.h"
#include "ns3/object.h"
#include "ns3/propagation-loss-model.h"

#include <map>
#include <string>

namespace ns3
{

/**
 * \ingroup subghz-fhss
 *
 * Loss between two devices, by channel and instant.
 */
class SubGhzFhssLevelSource : public Object
{
  public:
    static TypeId GetTypeId();
    ~SubGhzFhssLevelSource() override = default;

    /**
     * Loss from \p from to \p to, in dB, on \p channel, at \p when.
     *
     * Aborts when the pair cannot be answered for: a missing level is a hole in the
     * scenario, and a plausible default would hide it.
     */
    virtual double LossDb(const std::string& from,
                          const std::string& to,
                          uint32_t channel,
                          Time when) const = 0;

    /** Whether this source can answer for the ordered pair. */
    virtual bool Has(const std::string& from, const std::string& to) const = 0;

    /** One line naming what produced these levels, for the run's record. */
    virtual std::string Describe() const = 0;
};

/**
 * \ingroup subghz-fhss
 *
 * Levels read from a link table.
 *
 * A table of receive levels is converted to loss with the transmit power of the
 * *transmitting* device, so a scenario of unlike radios converts each pair with its own
 * power rather than one figure for all of them. A table of losses is used as it stands.
 * Channel and instant are ignored, and the description says so.
 */
class SubGhzFhssTabulatedLevelSource : public SubGhzFhssLevelSource
{
  public:
    static TypeId GetTypeId();

    /**
     * \param table the link table
     * \param txPowerDbm transmit power by device identifier, needed only when the table
     *        states receive levels
     */
    SubGhzFhssTabulatedLevelSource(const SubGhzFhssLinkTable& table,
                                   const std::map<std::string, double>& txPowerDbm);

    double LossDb(const std::string& from,
                  const std::string& to,
                  uint32_t channel,
                  Time when) const override;
    bool Has(const std::string& from, const std::string& to) const override;
    std::string Describe() const override;

  private:
    SubGhzFhssLinkTable m_table;
    std::map<std::string, double> m_txPowerDbm;
};

/**
 * \ingroup subghz-fhss
 *
 * Levels computed from positions by an ns-3 propagation loss model.
 *
 * The loss is taken from the mobility models as they stand when asked, so a device that
 * moves yields a level that changes over the run. The instant argument is accepted and not
 * used: this backend answers for the present, and a caller that wants another instant
 * needs a backend that can evaluate one.
 */
class SubGhzFhssPropagationLevelSource : public SubGhzFhssLevelSource
{
  public:
    static TypeId GetTypeId();

    /**
     * \param loss the propagation loss model
     * \param mobility one mobility model per device identifier
     * \param modelName the model's name, for the record
     */
    SubGhzFhssPropagationLevelSource(Ptr<PropagationLossModel> loss,
                                     const std::map<std::string, Ptr<MobilityModel>>& mobility,
                                     const std::string& modelName);

    double LossDb(const std::string& from,
                  const std::string& to,
                  uint32_t channel,
                  Time when) const override;
    bool Has(const std::string& from, const std::string& to) const override;
    std::string Describe() const override;

  private:
    Ptr<PropagationLossModel> m_loss;
    std::map<std::string, Ptr<MobilityModel>> m_mobility;
    std::string m_modelName;
};

} // namespace ns3

#endif /* SUBGHZ_FHSS_LEVEL_SOURCE_H */
