/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * What the air is, as the physical layer sees it.
 *
 * Whether two networks interfere is the question this module exists to answer, and the
 * answer depends on an abstraction that is itself in doubt. A shared-spectrum medium
 * charges an interferer only for the part of its power that lands in the victim's band; a
 * single-collision-domain medium charges it for all of its power, whatever channel it was
 * on. The second is cheaper and may be good enough, and
 * [H1](../../../docs/hypotheses.md#h1--abstraction-error) is the claim that it is not.
 *
 * That claim is answerable only if the two differ in one place. Everything else — who can
 * hear whom, the levels, the overlap in time, the noise floor, the order of events, the
 * random streams — is implemented once, here, and shared. A subclass supplies the
 * spectral overlap between two channels and nothing more, so the comparison is one program
 * in two configurations rather than two programs whose disagreements cannot be attributed.
 *
 * A receiver attaches by callback rather than by implementing an interface. Whether the
 * physical layer is an ns-3 `SpectrumPhy` is still open, and an inherited interface would
 * decide it here, in the wrong file.
 */

#ifndef SUBGHZ_FHSS_MEDIUM_H
#define SUBGHZ_FHSS_MEDIUM_H

#include "subghz-fhss-level-source.h"

#include "ns3/callback.h"
#include "ns3/nstime.h"
#include "ns3/object.h"
#include "ns3/packet.h"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace ns3
{

/**
 * \ingroup subghz-fhss
 *
 * One frame as it arrives at one receiver.
 *
 * The signal and the interference are separate numbers, and neither is a verdict: whether
 * this frame is received follows from the error curve of the receiving radio, which belongs
 * to the physical layer and must be the same whichever medium delivered the frame. A
 * medium that decided the outcome itself would make the two abstractions incomparable.
 */
struct SubGhzFhssReception
{
    Ptr<const Packet> packet;          //!< the frame
    std::string from;                  //!< device that transmitted it
    uint32_t channel{0};               //!< channel it was transmitted on
    Time start;                        //!< when the transmission began
    Time duration;                     //!< how long it occupied the air
    double signalDbm{0};               //!< received power of this frame
    double interferenceAndNoiseDbm{0}; //!< everything else in the band, over this frame
};

/**
 * \ingroup subghz-fhss
 *
 * The medium a transmission crosses.
 *
 * Deliberately *not* abstract in its mechanism: `Send` is final, and the only thing a
 * subclass decides is OverlapFraction().
 */
class SubGhzFhssMedium : public Object
{
  public:
    static TypeId GetTypeId();
    ~SubGhzFhssMedium() override = default;

    /** Where path loss comes from. Required before the first Send(). */
    void SetLevelSource(Ptr<SubGhzFhssLevelSource> levels);

    /**
     * Noise power in the occupied bandwidth of a receiver, in dBm. Required before the
     * first Send(): a default would be a physical constant invented in the wrong place.
     */
    void SetNoiseFloorDbm(double noiseFloorDbm);

    /**
     * Attaches a receiver under \p device.
     *
     * \param listeningChannel answers which channel the device is tuned to at an instant
     * \param receive called once per frame that reaches the device
     *
     * Refuses a duplicate name: two devices of one name in a scenario is a defect in the
     * topology, and the medium is where it would otherwise go unnoticed.
     */
    void Attach(const std::string& device,
                Callback<uint32_t, Time> listeningChannel,
                Callback<void, SubGhzFhssReception> receive);

    /**
     * A transmission starts now and occupies \p channel for \p duration.
     *
     * Delivery happens at the end of the transmission, not at its start, because the
     * interference a frame suffered is not known until the frame is over. A receiver
     * therefore learns the outcome of a frame when the frame finishes, which is also when
     * a real receiver does.
     */
    void Send(const std::string& from,
              Ptr<const Packet> packet,
              double txPowerDbm,
              uint32_t channel,
              Time duration);

    /** One line naming the abstraction, for the run's record. */
    virtual std::string Describe() const = 0;

  protected:
    /**
     * Fraction of an interferer's power that lands in the victim's band, in [0, 1].
     *
     * This is the whole difference between the two abstractions of H1.
     */
    virtual double OverlapFraction(uint32_t victimChannel, uint32_t interfererChannel) const = 0;

    void DoDispose() override;

  private:
    /** A transmission in the air, or recently enough in the air to still interfere. */
    struct Transmission
    {
        uint64_t id{0};
        std::string from;
        Ptr<const Packet> packet;
        double txPowerDbm{0};
        uint32_t channel{0};
        Time start;
        Time end;
        bool delivered{false};
    };

    /** Hands \p id to every receiver that was tuned to it, then forgets what it can. */
    void Deliver(uint64_t id);

    /** Interference plus noise, in watts, suffered by \p victim at \p device. */
    double InterferenceAndNoiseWatt(const Transmission& victim, const std::string& device) const;

    /** Drops records that can no longer interfere with anything still undelivered. */
    void Forget();

    struct Attachment
    {
        Callback<uint32_t, Time> listeningChannel;
        Callback<void, SubGhzFhssReception> receive;
    };

    std::map<std::string, Attachment> m_attached;
    std::vector<Transmission> m_transmissions;
    Ptr<SubGhzFhssLevelSource> m_levels;
    double m_noiseFloorDbm{0};
    bool m_noiseFloorSet{false};
    uint64_t m_nextId{1};
};

} // namespace ns3

#endif /* SUBGHZ_FHSS_MEDIUM_H */
