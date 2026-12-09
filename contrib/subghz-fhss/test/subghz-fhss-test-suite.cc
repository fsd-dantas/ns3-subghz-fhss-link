/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Test suite of the subghz-fhss module.
 *
 * Only FhssHopSequence is implemented so far, so only its arithmetic is asserted here.
 * Cases for the link-model loader, the spectral densities, the PHY and the MAC are
 * listed as they are written, so that the suite grows with the model rather than after
 * it.
 */

#include "ns3/fhss-hop-sequence.h"
#include "ns3/test.h"

using namespace ns3;

/**
 * Dwell indexing, channel selection and fit, including instants before the phase offset.
 */
class FhssHopSequenceTestCase : public TestCase
{
  public:
    FhssHopSequenceTestCase()
        : TestCase("FhssHopSequence maps time to channel and dwell")
    {
    }

  private:
    void DoRun() override
    {
        Ptr<FhssHopSequence> seq = CreateObject<FhssHopSequence>();
        const std::vector<uint32_t> hopSet = {4, 9, 1};
        seq->Configure(hopSet, MilliSeconds(100), MilliSeconds(20));

        // Dwell 0 runs [20 ms, 120 ms); the phase offset shifts every boundary.
        NS_TEST_ASSERT_MSG_EQ(seq->DwellIndexAt(MilliSeconds(20)), 0, "phase instant is dwell 0");
        NS_TEST_ASSERT_MSG_EQ(seq->DwellIndexAt(MilliSeconds(119)), 0, "end of dwell 0");
        NS_TEST_ASSERT_MSG_EQ(seq->DwellIndexAt(MilliSeconds(120)), 1, "start of dwell 1");

        // An instant before the phase offset belongs to the dwell before zero.
        NS_TEST_ASSERT_MSG_EQ(seq->DwellIndexAt(MilliSeconds(5)), -1, "before phase is dwell -1");

        // The set is traversed in order and wraps.
        NS_TEST_ASSERT_MSG_EQ(seq->ChannelAt(MilliSeconds(20)), 4u, "first channel");
        NS_TEST_ASSERT_MSG_EQ(seq->ChannelAt(MilliSeconds(120)), 9u, "second channel");
        NS_TEST_ASSERT_MSG_EQ(seq->ChannelAt(MilliSeconds(220)), 1u, "third channel");
        NS_TEST_ASSERT_MSG_EQ(seq->ChannelAt(MilliSeconds(320)), 4u, "set wraps");

        // Negative dwell indices must wrap to a valid channel, not read out of range.
        NS_TEST_ASSERT_MSG_EQ(seq->ChannelAt(MilliSeconds(5)), 1u, "dwell -1 wraps to last");

        NS_TEST_ASSERT_MSG_EQ(seq->DwellStartAt(MilliSeconds(150)),
                              MilliSeconds(120),
                              "start of the dwell containing 150 ms");
        NS_TEST_ASSERT_MSG_EQ(seq->TimeToNextDwell(MilliSeconds(150)),
                              MilliSeconds(70),
                              "time to the next boundary");

        // A frame must clear the synthesiser guard and end before the channel changes.
        const Time guard = MicroSeconds(500);
        NS_TEST_ASSERT_MSG_EQ(seq->FitsInDwell(MilliSeconds(20), MilliSeconds(1), guard),
                              false,
                              "a frame inside the guard does not fit");
        NS_TEST_ASSERT_MSG_EQ(seq->FitsInDwell(MilliSeconds(21), MilliSeconds(1), guard),
                              true,
                              "a frame after the guard fits");
        NS_TEST_ASSERT_MSG_EQ(seq->FitsInDwell(MilliSeconds(119), MilliSeconds(2), guard),
                              false,
                              "a frame crossing the boundary does not fit");
    }
};

/**
 * \ingroup subghz-fhss-test
 * Test suite of the module.
 */
class SubGhzFhssTestSuite : public TestSuite
{
  public:
    SubGhzFhssTestSuite()
        : TestSuite("subghz-fhss", Type::UNIT)
    {
        AddTestCase(new FhssHopSequenceTestCase, TestCase::Duration::QUICK);
        // TODO: link-model loader rejects an unknown key and an out-of-range value.
        // TODO: transmit density integrates to the requested power on the right channel.
        // TODO: two networks on overlapping channels interfere; on disjoint ones they do not.
        // TODO: attempt limit, stale discard and concatenation boundaries.
        // TODO: a relay forwards a whole frame and contends for the same air time.
        // TODO: same seed and run number reproduce a trace byte for byte.
    }
};

static SubGhzFhssTestSuite g_subGhzFhssTestSuite;
