/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Power spectral density for the 902-928 MHz channel plan.
 *
 * This is the piece mainline ns-3 does not provide: the lr-wpan spectrum helper builds
 * density for the 2.4 GHz channels only, so a sub-GHz scenario has no spectral layer even
 * when a sub-GHz PHY option is selected. The helper here builds a band structure and
 * transmit density over the ISM band so that overlap between networks, and between a
 * network and an interferer, is computed rather than assumed.
 */

#ifndef SUBGHZ_FHSS_SPECTRUM_VALUE_HELPER_H
#define SUBGHZ_FHSS_SPECTRUM_VALUE_HELPER_H

#include "ns3/spectrum-value.h"

#include <cstdint>

namespace ns3
{

/**
 * \ingroup subghz-fhss
 *
 * Builds transmit and noise spectral density for the sub-GHz channel plan.
 *
 * The plan is described by a lower edge, a channel spacing and a channel count, so that
 * a measured plan can replace the nominal one without code changes.
 */
class SubGhzFhssSpectrumValueHelper
{
  public:
    /**
     * \param lowerEdgeHz lower edge of the first channel
     * \param spacingHz channel spacing
     * \param channels number of channels in the plan
     * \param occupiedBandwidthHz occupied bandwidth of one transmission
     */
    SubGhzFhssSpectrumValueHelper(double lowerEdgeHz,
                                  double spacingHz,
                                  uint32_t channels,
                                  double occupiedBandwidthHz);

    /** Centre frequency of \p channel. */
    double CentreFrequencyHz(uint32_t channel) const;

    /** Transmit power spectral density of \p txPowerDbm on \p channel, in W/Hz. */
    Ptr<SpectrumValue> CreateTxPowerSpectralDensity(double txPowerDbm, uint32_t channel) const;

    /** Thermal noise density at \p noiseFigureDb, in W/Hz, over the whole plan. */
    Ptr<SpectrumValue> CreateNoisePowerSpectralDensity(double noiseFigureDb) const;

    /** Spectrum model of the plan, shared by every density this helper builds. */
    Ptr<const SpectrumModel> GetSpectrumModel() const;

  private:
    double m_lowerEdgeHz;
    double m_spacingHz;
    uint32_t m_channels;
    double m_occupiedBandwidthHz;
    Ptr<const SpectrumModel> m_model;
};

} // namespace ns3

#endif /* SUBGHZ_FHSS_SPECTRUM_VALUE_HELPER_H */
