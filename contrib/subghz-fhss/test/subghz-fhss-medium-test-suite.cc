/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * The air, and the one place the two abstractions of it differ.
 *
 * The point of these tests is not that the arithmetic is right in isolation. It is that
 * the two media agree on everything except the spectral overlap: who hears whom, the
 * levels, the weighting in time, the noise floor and the order of events are asserted on
 * both arms with the same numbers, so that a difference in a coexistence result can be
 * attributed to the abstraction and to nothing else. That is what makes H1 answerable.
 */

#include "ns3/abort.h"
#include "ns3/packet.h"
#include "ns3/simulator.h"
#include "ns3/subghz-fhss-level-source.h"
#include "ns3/subghz-fhss-link-table.h"
#include "ns3/subghz-fhss-medium.h"
#include "ns3/subghz-fhss-parameter-table.h"
#include "ns3/subghz-fhss-single-domain-medium.h"
#include "ns3/test.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

using namespace ns3;

namespace
{

/**
 * A medium in which only an interferer on the very same channel counts.
 *
 * It stands in for the shared-spectrum medium, whose real overlap comes from the band
 * structure and which cannot be built until the physical layer exists. For the purpose of
 * these tests the number it returns does not matter; what matters is that changing this one
 * function is the only way to change the outcome.
 */
class SameChannelMedium : public SubGhzFhssMedium
{
  public:
    static TypeId GetTypeId()
    {
        static TypeId tid = TypeId("ns3::SameChannelMediumForTest")
                                .SetParent<SubGhzFhssMedium>()
                                .SetGroupName("SubGhzFhss")
                                .AddConstructor<SameChannelMedium>();
        return tid;
    }

    std::string Describe() const override
    {
        return "same channel only, for test";
    }

  protected:
    double OverlapFraction(uint32_t victimChannel, uint32_t interfererChannel) const override
    {
        return victimChannel == interfererChannel ? 1.0 : 0.0;
    }
};

/** Records what arrived, and optionally transmits an acknowledgement on arrival. */
class Listener
{
  public:
    Listener(std::string name, uint32_t channel)
        : m_name(std::move(name)),
          m_channel(channel)
    {
    }

    void Attach(Ptr<SubGhzFhssMedium> medium)
    {
        m_medium = medium;
        medium->Attach(m_name,
                       MakeCallback(&Listener::ChannelAt, this),
                       MakeCallback(&Listener::Receive, this));
    }

    /** Transmit a reply of \p duration on \p channel the instant a frame arrives. */
    void ReplyOnReceipt(Time duration, uint32_t channel)
    {
        m_replyFor = duration;
        m_replyOn = channel;
    }

    uint32_t ChannelAt(Time) const
    {
        return m_channel;
    }

    void Receive(SubGhzFhssReception reception)
    {
        m_received.push_back(reception);
        if (m_replyFor > Time())
        {
            const Time once = m_replyFor;
            m_replyFor = Time();
            m_medium->Send(m_name, Create<Packet>(8), 20.0, m_replyOn, once);
        }
    }

    const std::vector<SubGhzFhssReception>& Received() const
    {
        return m_received;
    }

  private:
    std::string m_name;
    uint32_t m_channel;
    Ptr<SubGhzFhssMedium> m_medium;
    std::vector<SubGhzFhssReception> m_received;
    Time m_replyFor;
    uint32_t m_replyOn{0};
};

/** A flat table: every ordered pair among \p devices loses \p lossDb. */
SubGhzFhssLinkTable
FlatLinks(const std::vector<std::string>& devices, double lossDb)
{
    std::string text = "@table_id = links-flat\n@table_kind = links\n@quantity = loss_db\n";
    for (const std::string& from : devices)
    {
        for (const std::string& to : devices)
        {
            if (from != to)
            {
                text +=
                    "link." + from + "." + to + " = " + std::to_string(lossDb) + " : calibrated\n";
            }
        }
    }
    SubGhzFhssParameterTable raw;
    std::string error;
    NS_ABORT_MSG_UNLESS(SubGhzFhssParameterTable::TryFromText(text, "links", &raw, &error),
                        "the fixture does not parse: " << error);
    SubGhzFhssLinkTable links;
    NS_ABORT_MSG_UNLESS(SubGhzFhssLinkTable::TryFromTable(raw, &links, &error),
                        "the fixture does not apply: " << error);
    return links;
}

double
DbmToWatt(double dbm)
{
    return std::pow(10.0, (dbm - 30.0) / 10.0);
}

const double NOISE_DBM = -110.0;
const double LOSS_DB = 60.0;

} // namespace

/**
 * \ingroup subghz-fhss-test
 * Delivery: who hears a frame, with what level, and when.
 */
class MediumDeliveryTestCase : public TestCase
{
  public:
    MediumDeliveryTestCase()
        : TestCase("A frame reaches the devices tuned to its channel, at the end of the frame")
    {
    }

  private:
    void DoRun() override
    {
        Ptr<SubGhzFhssMedium> medium = CreateObject<SubGhzFhssSingleDomainMedium>();
        medium->SetLevelSource(
            CreateObject<SubGhzFhssTabulatedLevelSource>(FlatLinks({"a", "b", "c"}, LOSS_DB),
                                                         std::map<std::string, double>{}));
        medium->SetNoiseFloorDbm(NOISE_DBM);

        Listener a("a", 3);
        Listener b("b", 3);
        Listener c("c", 7);
        a.Attach(medium);
        b.Attach(medium);
        c.Attach(medium);

        // Asked for at 1 s, lasting 20 ms.
        Simulator::Schedule(Seconds(1),
                            &SubGhzFhssMedium::Send,
                            medium,
                            "a",
                            Create<Packet>(64),
                            30.0,
                            3,
                            MilliSeconds(20));

        // Nothing has been delivered one millisecond before the frame ends.
        Simulator::Schedule(Seconds(1) + MilliSeconds(19), [this, &b]() {
            NS_TEST_EXPECT_MSG_EQ(b.Received().size(),
                                  0u,
                                  "a frame is not delivered before it has finished");
        });

        Simulator::Stop(Seconds(2));
        Simulator::Run();

        NS_TEST_ASSERT_MSG_EQ(b.Received().size(), 1u, "the device on the same channel hears it");
        NS_TEST_EXPECT_MSG_EQ(c.Received().size(), 0u, "the device on another channel does not");
        NS_TEST_EXPECT_MSG_EQ(a.Received().size(), 0u, "and the sender does not hear itself");

        const SubGhzFhssReception& got = b.Received().front();
        NS_TEST_EXPECT_MSG_EQ(got.from, "a", "the frame says who sent it");
        NS_TEST_EXPECT_MSG_EQ(got.channel, 3u, "and on which channel");
        NS_TEST_EXPECT_MSG_EQ(got.start, Seconds(1), "and when it began");
        NS_TEST_EXPECT_MSG_EQ(got.duration, MilliSeconds(20), "and how long it lasted");
        NS_TEST_EXPECT_MSG_EQ_TOL(got.signalDbm,
                                  30.0 - LOSS_DB,
                                  1e-9,
                                  "the level is the transmit power less the loss the level "
                                  "source states");
        NS_TEST_EXPECT_MSG_EQ_TOL(got.interferenceAndNoiseDbm,
                                  NOISE_DBM,
                                  1e-9,
                                  "with nothing else in the air, interference is the noise "
                                  "floor and no more");
        Simulator::Destroy();
    }
};

/**
 * \ingroup subghz-fhss-test
 * The one difference between the two abstractions, on one scenario.
 */
class MediumAbstractionTestCase : public TestCase
{
  public:
    MediumAbstractionTestCase()
        : TestCase("Two media differ on a disjoint-channel interferer and agree on everything "
                   "else")
    {
    }

  private:
    /**
     * Runs one scenario: `a` transmits to `b` on channel 3 while `d` transmits on
     * \p interfererChannel for the whole of it. Returns what `b` recorded.
     */
    static SubGhzFhssReception Run(Ptr<SubGhzFhssMedium> medium, uint32_t interfererChannel)
    {
        medium->SetLevelSource(
            CreateObject<SubGhzFhssTabulatedLevelSource>(FlatLinks({"a", "b", "d"}, LOSS_DB),
                                                         std::map<std::string, double>{}));
        medium->SetNoiseFloorDbm(NOISE_DBM);

        Listener a("a", 3);
        Listener b("b", 3);
        Listener d("d", interfererChannel);
        a.Attach(medium);
        b.Attach(medium);
        d.Attach(medium);

        Simulator::Schedule(Seconds(1),
                            &SubGhzFhssMedium::Send,
                            medium,
                            "a",
                            Create<Packet>(64),
                            30.0,
                            3,
                            MilliSeconds(20));
        Simulator::Schedule(Seconds(1),
                            &SubGhzFhssMedium::Send,
                            medium,
                            "d",
                            Create<Packet>(64),
                            30.0,
                            interfererChannel,
                            MilliSeconds(20));
        Simulator::Stop(Seconds(2));
        Simulator::Run();
        NS_ABORT_MSG_IF(b.Received().empty(), "the frame under test was not delivered");
        const SubGhzFhssReception got = b.Received().front();
        Simulator::Destroy();
        return got;
    }

    void DoRun() override
    {
        // An interferer on the same channel: both abstractions charge it in full, so they
        // must agree exactly.
        const SubGhzFhssReception sameOnSingle =
            Run(CreateObject<SubGhzFhssSingleDomainMedium>(), 3);
        const SubGhzFhssReception sameOnSpectral = Run(CreateObject<SameChannelMedium>(), 3);
        NS_TEST_EXPECT_MSG_EQ_TOL(sameOnSingle.interferenceAndNoiseDbm,
                                  sameOnSpectral.interferenceAndNoiseDbm,
                                  1e-9,
                                  "on one channel the two abstractions are the same model");

        const double full = DbmToWatt(30.0 - LOSS_DB) + DbmToWatt(NOISE_DBM);
        NS_TEST_EXPECT_MSG_EQ_TOL(DbmToWatt(sameOnSingle.interferenceAndNoiseDbm),
                                  full,
                                  full * 1e-9,
                                  "and both charge the interferer its whole received power");

        // On a disjoint channel they must not agree: this is the abstraction error of H1,
        // and if these two numbers ever matched, the comparator would be measuring nothing.
        const SubGhzFhssReception apartOnSingle =
            Run(CreateObject<SubGhzFhssSingleDomainMedium>(), 9);
        const SubGhzFhssReception apartOnSpectral = Run(CreateObject<SameChannelMedium>(), 9);

        NS_TEST_EXPECT_MSG_EQ_TOL(apartOnSingle.interferenceAndNoiseDbm,
                                  sameOnSingle.interferenceAndNoiseDbm,
                                  1e-9,
                                  "one collision domain does not care which channel the "
                                  "interferer used");
        NS_TEST_EXPECT_MSG_EQ_TOL(apartOnSpectral.interferenceAndNoiseDbm,
                                  NOISE_DBM,
                                  1e-9,
                                  "a spectral medium charges a disjoint interferer nothing");
        NS_TEST_EXPECT_MSG_EQ(apartOnSingle.interferenceAndNoiseDbm >
                                  apartOnSpectral.interferenceAndNoiseDbm + 10.0,
                              true,
                              "so the two must disagree, and by a wide margin, or H1 has no "
                              "comparator");

        // Everything that is not the abstraction must be identical on both arms.
        NS_TEST_EXPECT_MSG_EQ_TOL(apartOnSingle.signalDbm,
                                  apartOnSpectral.signalDbm,
                                  1e-9,
                                  "the wanted signal is the same on both");
        NS_TEST_EXPECT_MSG_EQ(apartOnSingle.start,
                              apartOnSpectral.start,
                              "and so is the timing of events");
        NS_TEST_EXPECT_MSG_EQ(apartOnSingle.duration, apartOnSpectral.duration, "and the length");
    }
};

/**
 * \ingroup subghz-fhss-test
 * Interference is weighted by the time it overlaps, and a reply mid-stream does not corrupt
 * the medium's bookkeeping.
 */
class MediumOverlapTestCase : public TestCase
{
  public:
    MediumOverlapTestCase()
        : TestCase("Interference is charged for the time it overlaps, and a reply on receipt is "
                   "safe")
    {
    }

  private:
    void DoRun() override
    {
        Ptr<SubGhzFhssMedium> medium = CreateObject<SubGhzFhssSingleDomainMedium>();
        medium->SetLevelSource(
            CreateObject<SubGhzFhssTabulatedLevelSource>(FlatLinks({"a", "b", "d"}, LOSS_DB),
                                                         std::map<std::string, double>{}));
        medium->SetNoiseFloorDbm(NOISE_DBM);

        Listener a("a", 3);
        Listener b("b", 3);
        Listener d("d", 3);
        a.Attach(medium);
        b.Attach(medium);
        d.Attach(medium);

        // `a` transmits for 20 ms from 1 s. `d` transmits for 10 ms from 1 s, so it
        // overlaps exactly half of it.
        Simulator::Schedule(Seconds(1),
                            &SubGhzFhssMedium::Send,
                            medium,
                            "a",
                            Create<Packet>(64),
                            30.0,
                            3,
                            MilliSeconds(20));
        Simulator::Schedule(Seconds(1),
                            &SubGhzFhssMedium::Send,
                            medium,
                            "d",
                            Create<Packet>(64),
                            30.0,
                            3,
                            MilliSeconds(10));
        Simulator::Stop(Seconds(2));
        Simulator::Run();

        NS_TEST_ASSERT_MSG_EQ(b.Received().size(), 2u, "both frames reach b");
        // The 20 ms frame is delivered second, and is the one half-overlapped.
        const SubGhzFhssReception& longer = b.Received().back();
        NS_TEST_ASSERT_MSG_EQ(longer.duration, MilliSeconds(20), "the longer frame is the later");
        const double want = DbmToWatt(30.0 - LOSS_DB) * 0.5 + DbmToWatt(NOISE_DBM);
        NS_TEST_EXPECT_MSG_EQ_TOL(DbmToWatt(longer.interferenceAndNoiseDbm),
                                  want,
                                  want * 1e-9,
                                  "an interferer present for half the frame is charged for "
                                  "half of its power");
        Simulator::Destroy();

        // A sequential interferer is not an interferer at all.
        Ptr<SubGhzFhssMedium> second = CreateObject<SubGhzFhssSingleDomainMedium>();
        second->SetLevelSource(
            CreateObject<SubGhzFhssTabulatedLevelSource>(FlatLinks({"a", "b", "d"}, LOSS_DB),
                                                         std::map<std::string, double>{}));
        second->SetNoiseFloorDbm(NOISE_DBM);
        Listener a2("a", 3);
        Listener b2("b", 3);
        Listener d2("d", 3);
        a2.Attach(second);
        b2.Attach(second);
        // `d` replies the moment it hears something, which re-enters the medium from inside
        // a delivery. This is the acknowledgement pattern, and it is a regression test:
        // holding a reference into the medium's own records across delivery would not
        // survive it.
        d2.ReplyOnReceipt(MilliSeconds(5), 3);
        d2.Attach(second);

        Simulator::Schedule(Seconds(1),
                            &SubGhzFhssMedium::Send,
                            second,
                            "a",
                            Create<Packet>(64),
                            30.0,
                            3,
                            MilliSeconds(20));
        Simulator::Stop(Seconds(2));
        Simulator::Run();

        NS_TEST_ASSERT_MSG_EQ(d2.Received().size(), 1u, "d hears the frame it replies to");
        NS_TEST_ASSERT_MSG_EQ(b2.Received().size(),
                              2u,
                              "b hears the frame and the reply that followed it");
        NS_TEST_EXPECT_MSG_EQ_TOL(b2.Received().back().interferenceAndNoiseDbm,
                                  NOISE_DBM,
                                  1e-9,
                                  "the reply began after the frame ended, so neither "
                                  "interfered with the other");
        Simulator::Destroy();
    }
};

/**
 * \ingroup subghz-fhss-test
 * Test suite of the medium.
 */
class SubGhzFhssMediumTestSuite : public TestSuite
{
  public:
    SubGhzFhssMediumTestSuite()
        : TestSuite("subghz-fhss-medium", Type::UNIT)
    {
        AddTestCase(new MediumDeliveryTestCase, TestCase::Duration::QUICK);
        AddTestCase(new MediumAbstractionTestCase, TestCase::Duration::QUICK);
        AddTestCase(new MediumOverlapTestCase, TestCase::Duration::QUICK);
    }
};

static SubGhzFhssMediumTestSuite g_subGhzFhssMediumTestSuite;
