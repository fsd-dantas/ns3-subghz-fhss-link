/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "subghz-fhss-spectrum-value-helper.h"

#include "ns3/abort.h"
#include "ns3/log.h"
#include "ns3/spectrum-model.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <tuple>

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("SubGhzFhssSpectrumValueHelper");

namespace
{

/**
 * Sub-bands per channel.
 *
 * The band structure is finer than the channel spacing on purpose. At one band per
 * channel, two transmissions either occupy the same band or they do not, and interference
 * collapses to a test of channel equality — which would make "whether two networks
 * interfere follows from their spectra" a claim the representation cannot express.
 * Subdividing lets an occupied bandwidth overlap a neighbour partially, which is what the
 * selectivity and adjacent-channel work needs and what an honest coexistence result
 * depends on.
 */
constexpr uint32_t SUB_BANDS_PER_CHANNEL = 4;

/** Boltzmann's constant times 290 K, in W/Hz: the thermal noise floor, −174 dBm/Hz. */
constexpr double THERMAL_NOISE_W_PER_HZ = 1.38064852e-23 * 290.0;

/**
 * Channels' worth of guard band modelled beyond each end of the plan.
 *
 * An occupied bandwidth wider than the channel spacing spills past the edge channels. With
 * the band structure stopping at the plan, that spill would fall outside the model and be
 * dropped, so the density would integrate to less than the power asked for — on the first
 * and last channels only, and silently. A margin at each end makes the spill
 * representable.
 *
 * The margin belongs to the plan and not to the device: it must not depend on the occupied
 * bandwidth. Two helpers that disagreed about the band structure would build densities on
 * different spectrum models, and ns-3 refuses arithmetic across models, so devices of
 * unlike occupied bandwidth could never interfere — which is the whole point of modelling
 * heterogeneous devices. The admissible occupied bandwidth is bounded by this margin
 * instead, and the constructor refuses anything wider.
 */
constexpr uint32_t GUARD_CHANNELS = 1;

/**
 * Returns the one spectrum model for a plan, building it once.
 *
 * Two SpectrumModel instances with identical bands are *not* interchangeable in ns-3:
 * each carries a uid, and arithmetic between values of different models is rejected. Every
 * device in a scenario therefore has to be handed the same instance, or nothing can be
 * added to anything. Caching by the plan makes that automatic instead of a rule somebody
 * has to remember.
 */
Ptr<const SpectrumModel>
ModelForPlan(double lowerEdgeHz, double spacingHz, uint32_t channels)
{
    using Key = std::tuple<double, double, uint32_t>;
    static std::map<Key, Ptr<const SpectrumModel>> cache;

    const Key key{lowerEdgeHz, spacingHz, channels};
    const auto found = cache.find(key);
    if (found != cache.end())
    {
        return found->second;
    }

    const double width = spacingHz / SUB_BANDS_PER_CHANNEL;
    const uint32_t count = (channels + 2 * GUARD_CHANNELS) * SUB_BANDS_PER_CHANNEL;
    const double firstEdge = lowerEdgeHz - GUARD_CHANNELS * spacingHz;
    Bands bands;
    bands.reserve(count);
    for (uint32_t i = 0; i < count; ++i)
    {
        BandInfo band;
        band.fl = firstEdge + i * width;
        band.fh = band.fl + width;
        band.fc = band.fl + width / 2;
        bands.push_back(band);
    }

    Ptr<const SpectrumModel> model = Create<SpectrumModel>(bands);
    cache[key] = model;
    return model;
}

} // namespace

SubGhzFhssSpectrumValueHelper::SubGhzFhssSpectrumValueHelper(double lowerEdgeHz,
                                                             double spacingHz,
                                                             uint32_t channels,
                                                             double occupiedBandwidthHz)
    : m_lowerEdgeHz(lowerEdgeHz),
      m_spacingHz(spacingHz),
      m_channels(channels),
      m_occupiedBandwidthHz(occupiedBandwidthHz)
{
    NS_ABORT_MSG_UNLESS(lowerEdgeHz > 0, "the lower edge of the plan must be positive");
    NS_ABORT_MSG_UNLESS(spacingHz > 0, "the channel spacing must be positive");
    NS_ABORT_MSG_UNLESS(channels > 0, "a plan needs at least one channel");
    NS_ABORT_MSG_UNLESS(occupiedBandwidthHz > 0, "the occupied bandwidth must be positive");
    // Refused rather than clipped: a density that quietly integrates to less than the
    // requested power would bias exactly the coexistence results this layer exists to
    // produce, and only on the edge channels, where nobody would look for it.
    const double widest = (1 + 2 * GUARD_CHANNELS) * spacingHz;
    NS_ABORT_MSG_IF(occupiedBandwidthHz > widest,
                    "an occupied bandwidth of " << occupiedBandwidthHz << " Hz exceeds the "
                                                << widest << " Hz this plan can represent "
                                                << "(spacing " << spacingHz << " Hz plus "
                                                << GUARD_CHANNELS << " guard channel(s) each "
                                                << "side); widen the guard band");
    m_model = ModelForPlan(lowerEdgeHz, spacingHz, channels);
}

double
SubGhzFhssSpectrumValueHelper::CentreFrequencyHz(uint32_t channel) const
{
    NS_ABORT_MSG_UNLESS(channel < m_channels,
                        "channel " << channel << " is outside a plan of " << m_channels
                                   << " channels");
    return m_lowerEdgeHz + (channel + 0.5) * m_spacingHz;
}

Ptr<SpectrumValue>
SubGhzFhssSpectrumValueHelper::CreateTxPowerSpectralDensity(double txPowerDbm,
                                                            uint32_t channel) const
{
    const double centre = CentreFrequencyHz(channel);
    const double occupiedLow = centre - m_occupiedBandwidthHz / 2;
    const double occupiedHigh = centre + m_occupiedBandwidthHz / 2;

    const double powerW = std::pow(10.0, (txPowerDbm - 30.0) / 10.0);
    // Uniform across the occupied bandwidth. A band that the occupied range covers only in
    // part carries the average density over that band, so that density times band width
    // still integrates to the power that was asked for.
    const double densityInBand = powerW / m_occupiedBandwidthHz;

    Ptr<SpectrumValue> psd = Create<SpectrumValue>(m_model);
    std::size_t index = 0;
    for (auto band = m_model->Begin(); band != m_model->End(); ++band, ++index)
    {
        const double overlap =
            std::max(0.0, std::min(band->fh, occupiedHigh) - std::max(band->fl, occupiedLow));
        if (overlap > 0)
        {
            (*psd)[index] = densityInBand * (overlap / (band->fh - band->fl));
        }
    }
    return psd;
}

Ptr<SpectrumValue>
SubGhzFhssSpectrumValueHelper::CreateNoisePowerSpectralDensity(double noiseFigureDb) const
{
    NS_ABORT_MSG_UNLESS(noiseFigureDb >= 0, "a noise figure is not negative");
    const double density = THERMAL_NOISE_W_PER_HZ * std::pow(10.0, noiseFigureDb / 10.0);

    Ptr<SpectrumValue> psd = Create<SpectrumValue>(m_model);
    std::size_t index = 0;
    for (auto band = m_model->Begin(); band != m_model->End(); ++band, ++index)
    {
        (*psd)[index] = density;
    }
    return psd;
}

Ptr<const SpectrumModel>
SubGhzFhssSpectrumValueHelper::GetSpectrumModel() const
{
    return m_model;
}

} // namespace ns3
