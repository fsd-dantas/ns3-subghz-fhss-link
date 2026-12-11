/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Tests of the spectral densities and of the two sources of receive level.
 *
 * The density tests are quantitative on purpose: a power spectral density that looks
 * plausible but does not integrate to the power that was asked for would make every
 * downstream level wrong by a constant nobody would notice.
 */

#include "ns3/abort.h"
#include "ns3/constant-position-mobility-model.h"
#include "ns3/propagation-loss-model.h"
#include "ns3/subghz-fhss-level-source.h"
#include "ns3/subghz-fhss-parameter-table.h"
#include "ns3/subghz-fhss-spectrum-value-helper.h"
#include "ns3/test.h"

#include <cmath>
#include <map>
#include <string>

using namespace ns3;

namespace
{

/** Integrates a density over its own band structure, giving power in watts. */
double
IntegratePower(Ptr<const SpectrumValue> psd)
{
    double total = 0;
    std::size_t index = 0;
    for (auto band = psd->ConstBandsBegin(); band != psd->ConstBandsEnd(); ++band, ++index)
    {
        total += (*psd)[index] * (band->fh - band->fl);
    }
    return total;
}

double
DbmToWatt(double dbm)
{
    return std::pow(10.0, (dbm - 30.0) / 10.0);
}

Ptr<ConstantPositionMobilityModel>
At(double x, double y, double z)
{
    Ptr<ConstantPositionMobilityModel> m = CreateObject<ConstantPositionMobilityModel>();
    m->SetPosition(Vector(x, y, z));
    return m;
}

} // namespace

/**
 * \ingroup subghz-fhss-test
 * Power spectral density over the channel plan.
 */
class SpectrumValueHelperTestCase : public TestCase
{
  public:
    SpectrumValueHelperTestCase()
        : TestCase("Transmit density integrates to the requested power on the right channel")
    {
    }

  private:
    void DoRun() override
    {
        // A 25-channel plan of 200 kHz, each transmission occupying 180 kHz.
        const double lowerEdge = 902e6;
        const double spacing = 200e3;
        const uint32_t channels = 25;
        const double occupied = 180e3;
        const SubGhzFhssSpectrumValueHelper helper(lowerEdge, spacing, channels, occupied);

        NS_TEST_EXPECT_MSG_EQ(helper.CentreFrequencyHz(0),
                              lowerEdge + spacing / 2,
                              "the first channel is centred half a spacing up from the edge");
        NS_TEST_EXPECT_MSG_EQ(helper.CentreFrequencyHz(24),
                              lowerEdge + 24.5 * spacing,
                              "and the last one follows the same rule");

        // The density must carry exactly the power that was asked for.
        for (const double dbm : {0.0, 20.0, 30.0})
        {
            Ptr<SpectrumValue> psd = helper.CreateTxPowerSpectralDensity(dbm, 7);
            const double want = DbmToWatt(dbm);
            const double got = IntegratePower(psd);
            NS_TEST_EXPECT_MSG_EQ_TOL(got,
                                      want,
                                      want * 1e-9,
                                      "a density for " << dbm << " dBm should integrate to " << want
                                                       << " W, and gives " << got);
        }

        // And it must carry it on the channel asked for, not a neighbour. Power inside the
        // occupied range of channel 7 is the whole of it.
        Ptr<SpectrumValue> psd = helper.CreateTxPowerSpectralDensity(20.0, 7);
        const double centre = helper.CentreFrequencyHz(7);
        double inside = 0;
        double outside = 0;
        std::size_t index = 0;
        for (auto band = psd->ConstBandsBegin(); band != psd->ConstBandsEnd(); ++band, ++index)
        {
            const double power = (*psd)[index] * (band->fh - band->fl);
            const bool within =
                band->fc > centre - occupied / 2 && band->fc < centre + occupied / 2;
            (within ? inside : outside) += power;
        }
        NS_TEST_EXPECT_MSG_EQ_TOL(inside,
                                  DbmToWatt(20.0),
                                  DbmToWatt(20.0) * 1e-6,
                                  "the power sits within the occupied range of the channel");
        NS_TEST_EXPECT_MSG_EQ_TOL(outside,
                                  0.0,
                                  DbmToWatt(20.0) * 1e-6,
                                  "and none of it lands outside");

        // Two helpers describing one plan must share the model instance: ns-3 refuses
        // arithmetic between values of different models, so devices built separately could
        // not otherwise interfere with one another at all.
        const SubGhzFhssSpectrumValueHelper other(lowerEdge, spacing, channels, occupied);
        NS_TEST_EXPECT_MSG_EQ(helper.GetSpectrumModel()->GetUid(),
                              other.GetSpectrumModel()->GetUid(),
                              "one plan is one spectrum model");
        NS_TEST_EXPECT_MSG_EQ(helper.GetSpectrumModel()->GetNumBands() > channels,
                              true,
                              "the band structure is finer than the channel spacing, so that "
                              "partial overlap between channels can be represented");

        // The noise floor at a 0 dB figure is thermal, and a figure raises it by its own
        // number of decibels.
        Ptr<SpectrumValue> quiet = helper.CreateNoisePowerSpectralDensity(0.0);
        Ptr<SpectrumValue> noisy = helper.CreateNoisePowerSpectralDensity(10.0);
        NS_TEST_EXPECT_MSG_EQ_TOL((*quiet)[0],
                                  4.0e-21,
                                  1e-22,
                                  "the thermal floor is about -174 dBm/Hz");
        NS_TEST_EXPECT_MSG_EQ_TOL((*noisy)[0] / (*quiet)[0],
                                  10.0,
                                  1e-9,
                                  "a 10 dB noise figure is ten times the power");
    }
};

/**
 * \ingroup subghz-fhss-test
 * The edge channels of the plan, where power can be lost without anyone noticing.
 *
 * An occupied bandwidth wider than the channel spacing spills past the first and last
 * channels. If the band structure stopped at the plan, the spill would be dropped and the
 * density would integrate to less than the requested power — on two channels out of
 * twenty-five, in a quantity nobody would think to look for. A guard band at each end
 * keeps the integral exact; an occupied bandwidth wider than the guard is refused by the
 * constructor rather than clipped, which is not exercised here because the refusal aborts.
 */
class SpectrumEdgeChannelTestCase : public TestCase
{
  public:
    SpectrumEdgeChannelTestCase()
        : TestCase("Power is conserved on the edge channels when a transmission is wider than "
                   "the spacing")
    {
    }

  private:
    void DoRun() override
    {
        const double lowerEdge = 902e6;
        const double spacing = 200e3;
        const uint32_t channels = 25;
        // Wider than the spacing, so each transmission overlaps its neighbours and, on the
        // edge channels, reaches past the plan.
        const double occupied = 500e3;
        const SubGhzFhssSpectrumValueHelper helper(lowerEdge, spacing, channels, occupied);

        const double want = DbmToWatt(20.0);
        for (const uint32_t channel : {0u, 1u, 12u, channels - 2, channels - 1})
        {
            const double got = IntegratePower(helper.CreateTxPowerSpectralDensity(20.0, channel));
            NS_TEST_EXPECT_MSG_EQ_TOL(got,
                                      want,
                                      want * 1e-9,
                                      "channel " << channel << " should carry " << want
                                                 << " W like any other, and carries " << got);
        }

        // The guard band is part of the plan and not of the device: a narrow and a wide
        // transmitter must land on the same spectrum model, or ns-3 would refuse to add
        // their densities together and unlike devices could never interfere.
        const SubGhzFhssSpectrumValueHelper narrow(lowerEdge, spacing, channels, 180e3);
        NS_TEST_EXPECT_MSG_EQ(narrow.GetSpectrumModel()->GetUid(),
                              helper.GetSpectrumModel()->GetUid(),
                              "occupied bandwidth must not change the band structure");
    }
};

/**
 * \ingroup subghz-fhss-test
 * The two sources of receive level.
 */
class LevelSourceTestCase : public TestCase
{
  public:
    LevelSourceTestCase()
        : TestCase("Levels come from a table or from a propagation model, and say which")
    {
    }

  private:
    /**
     * Builds a link table from \p text, for use as a fixture.
     *
     * A fixture that does not parse is a defect in this test rather than a result about
     * the module, so it aborts instead of reporting a failure. The NS_TEST macros are also
     * unusable here: they expand to a bare `return`, which a function returning a value
     * cannot do. Refusals of malformed input are the input suite's subject, not this one's.
     */
    static SubGhzFhssLinkTable Links(const std::string& text)
    {
        SubGhzFhssParameterTable raw;
        std::string error;
        NS_ABORT_MSG_UNLESS(SubGhzFhssParameterTable::TryFromText(text, "links", &raw, &error),
                            "the fixture does not parse: " << error);
        SubGhzFhssLinkTable links;
        NS_ABORT_MSG_UNLESS(SubGhzFhssLinkTable::TryFromTable(raw, &links, &error),
                            "the fixture does not apply: " << error);
        return links;
    }

    void DoRun() override
    {
        // A table of receive levels converts with the transmit power of the transmitter,
        // so that unlike radios in one scenario each convert with their own.
        const SubGhzFhssLinkTable levels = Links("@table_id = links-0\n"
                                                 "@table_kind = links\n"
                                                 "@quantity = rx_level_dbm\n"
                                                 "@calibrated = true\n"
                                                 "link.ap.e1 = -65 : calibrated\n"
                                                 "link.e1.ap = -70 : calibrated\n");
        const std::map<std::string, double> power = {{"ap", 30.0}, {"e1", 20.0}};
        const SubGhzFhssTabulatedLevelSource tabulated(levels, power);

        NS_TEST_EXPECT_MSG_EQ(tabulated.LossDb("ap", "e1", 3, Seconds(1)),
                              95.0,
                              "30 dBm arriving at -65 dBm is 95 dB of loss");
        NS_TEST_EXPECT_MSG_EQ(tabulated.LossDb("e1", "ap", 3, Seconds(1)),
                              90.0,
                              "the other direction converts with its own transmit power");
        NS_TEST_EXPECT_MSG_EQ(tabulated.LossDb("ap", "e1", 19, Seconds(400)),
                              tabulated.LossDb("ap", "e1", 3, Seconds(1)),
                              "a table does not vary with channel or time");
        NS_TEST_EXPECT_MSG_EQ(tabulated.Has("ap", "ghost"), false, "an absent pair is absent");
        NS_TEST_EXPECT_MSG_EQ(
            tabulated.Describe().find("links-0") != std::string::npos,
            true,
            "the description names the table, and says: " << tabulated.Describe());

        // A table of losses is used as it stands, and needs no transmit power at all.
        const SubGhzFhssLinkTable losses = Links("@table_id = links-1\n"
                                                 "@table_kind = links\n"
                                                 "@quantity = loss_db\n"
                                                 "link.ap.e1 = 88.5 : nominal\n");
        const SubGhzFhssTabulatedLevelSource direct(losses, {});
        NS_TEST_EXPECT_MSG_EQ(direct.LossDb("ap", "e1", 0, Seconds(0)),
                              88.5,
                              "a loss is already a loss");

        // Levels from positions: any placed pair can be asked about, which is what makes a
        // shape nobody has built runnable.
        Ptr<LogDistancePropagationLossModel> loss = CreateObject<LogDistancePropagationLossModel>();
        std::map<std::string, Ptr<MobilityModel>> where;
        where["ap"] = At(0, 0, 10);
        where["near"] = At(100, 0, 4);
        where["far"] = At(2000, 0, 4);
        const SubGhzFhssPropagationLevelSource predicted(loss, where, "log-distance");

        const double toNear = predicted.LossDb("ap", "near", 0, Seconds(0));
        const double toFar = predicted.LossDb("ap", "far", 0, Seconds(0));
        NS_TEST_EXPECT_MSG_EQ(toNear > 0, true, "loss is a positive number of decibels");
        NS_TEST_EXPECT_MSG_EQ(toFar > toNear,
                              true,
                              "the farther device loses more: " << toFar << " against " << toNear);
        NS_TEST_EXPECT_MSG_EQ_TOL(predicted.LossDb("near", "ap", 0, Seconds(0)),
                                  toNear,
                                  1e-9,
                                  "this model is reciprocal, and the source does not pretend "
                                  "otherwise");
        NS_TEST_EXPECT_MSG_EQ(predicted.Has("ap", "ap"), false, "a device is not a link to itself");
        NS_TEST_EXPECT_MSG_EQ(
            predicted.Describe().find("predicted") != std::string::npos,
            true,
            "the description says the levels were predicted, and says: " << predicted.Describe());

        // A device that moves yields a level that changes, which is the whole reason the
        // interface carries an instant.
        Ptr<ConstantPositionMobilityModel> walker = At(100, 0, 4);
        std::map<std::string, Ptr<MobilityModel>> moving;
        moving["ap"] = where["ap"];
        moving["walker"] = walker;
        const SubGhzFhssPropagationLevelSource overTime(loss, moving, "log-distance");
        const double before = overTime.LossDb("ap", "walker", 0, Seconds(0));
        walker->SetPosition(Vector(1000, 0, 4));
        const double after = overTime.LossDb("ap", "walker", 0, Seconds(10));
        NS_TEST_EXPECT_MSG_EQ(after > before,
                              true,
                              "a device that moved away loses more than it did");
    }
};

/**
 * \ingroup subghz-fhss-test
 * Test suite of the spectral and level layer.
 */
class SubGhzFhssSpectralTestSuite : public TestSuite
{
  public:
    SubGhzFhssSpectralTestSuite()
        : TestSuite("subghz-fhss-spectral", Type::UNIT)
    {
        AddTestCase(new SpectrumValueHelperTestCase, TestCase::Duration::QUICK);
        AddTestCase(new SpectrumEdgeChannelTestCase, TestCase::Duration::QUICK);
        AddTestCase(new LevelSourceTestCase, TestCase::Duration::QUICK);
    }
};

static SubGhzFhssSpectralTestSuite g_subGhzFhssSpectralTestSuite;
