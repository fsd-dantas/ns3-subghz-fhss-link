/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Physical layer of a sub-GHz frequency-hopping radio, over a spectrum channel.
 *
 * Replaces a margin-only error model with one computed from received power and
 * interference on the occupied channel. Interference is whatever else is transmitting
 * with spectral overlap at that instant, which is what makes coexistence of several
 * networks, and injected interference, representable.
 */

#ifndef SUBGHZ_FHSS_SPECTRUM_PHY_H
#define SUBGHZ_FHSS_SPECTRUM_PHY_H

#include "fhss-hop-sequence.h"
#include "subghz-fhss-profiles.h"
#include "subghz-fhss-spectrum-value-helper.h"

#include "ns3/event-id.h"
#include "ns3/mobility-model.h"
#include "ns3/net-device.h"
#include "ns3/packet.h"
#include "ns3/random-variable-stream.h"
#include "ns3/spectrum-channel.h"
#include "ns3/spectrum-phy.h"
#include "ns3/traced-callback.h"

namespace ns3
{

/**
 * \ingroup subghz-fhss
 *
 * State of the radio, as simulator bookkeeping rather than a claim about the device.
 */
enum class SubGhzFhssPhyState
{
    Idle,
    Transmitting,
    Receiving,
    Switching
};

/**
 * \ingroup subghz-fhss
 *
 * Spectrum PHY of one radio.
 *
 * Transmission occupies the channel given by the network's hop sequence at the instant
 * the frame starts, and a frame never crosses a dwell boundary. Reception integrates
 * received power over the occupied band and decides the frame outcome from the
 * signal-to-interference-and-noise ratio against the thresholds in the link model.
 */
class SubGhzFhssSpectrumPhy : public SpectrumPhy
{
  public:
    static TypeId GetTypeId();

    /** Signature of the "FrameOutcome" trace source. */
    typedef void (*FrameOutcomeTracedCallback)(uint32_t channel,
                                               double rxPowerDbm,
                                               double sinrDb,
                                               bool success);

    // SpectrumPhy
    void SetDevice(Ptr<NetDevice> d) override;
    Ptr<NetDevice> GetDevice() const override;
    void SetMobility(Ptr<MobilityModel> m) override;
    Ptr<MobilityModel> GetMobility() const override;
    void SetChannel(Ptr<SpectrumChannel> c) override;
    Ptr<const SpectrumModel> GetRxSpectrumModel() const override;
    Ptr<Object> GetAntenna() const override;
    void StartRx(Ptr<SpectrumSignalParameters> params) override;

    /** Installs the device's radio profile, its network's schedule, the hop sequence and
     * the error stream. */
    void Configure(const SubGhzFhssRadioProfile& radio,
                   const SubGhzFhssScheduleProfile& schedule,
                   Ptr<FhssHopSequence> sequence,
                   Ptr<UniformRandomVariable> errorStream);

    /**
     * Starts a frame of \p payloadBytes now, on the channel the sequence gives for this
     * instant. Returns false when the radio is not idle.
     */
    bool StartTx(Ptr<Packet> frame, uint32_t payloadBytes);

    /** Air time of a frame carrying \p payloadBytes, at the profile's rate. */
    Time FrameDuration(uint32_t payloadBytes) const;

    SubGhzFhssPhyState GetState() const;

  protected:
    void DoDispose() override;

  private:
    void EndTx();
    void EndRx();
    /** Frame error rate from the margin over sensitivity, used when no interferer overlaps. */
    double FrameErrorRateFromMargin(double rxDbm) const;
    /** Frame error rate from the signal-to-interference-and-noise ratio. */
    double FrameErrorRateFromSinr(double sinrDb) const;

    Ptr<NetDevice> m_device;
    Ptr<MobilityModel> m_mobility;
    Ptr<SpectrumChannel> m_channel;
    Ptr<FhssHopSequence> m_sequence;
    Ptr<UniformRandomVariable> m_errorStream;
    SubGhzFhssRadioProfile m_radio;
    SubGhzFhssScheduleProfile m_schedule;
    SubGhzFhssPhyState m_state{SubGhzFhssPhyState::Idle};
    EventId m_endEvent;
    TracedCallback<uint32_t, double, double, bool> m_frameOutcomeTrace;
};

} // namespace ns3

#endif /* SUBGHZ_FHSS_SPECTRUM_PHY_H */
