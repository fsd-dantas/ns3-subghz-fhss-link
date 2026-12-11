/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Tests of the input layer: the parameter table, the three profiles and the link table.
 *
 * Most of what follows asserts a *refusal*. That is the point of the layer: a table or a
 * descriptor that cannot be used must be rejected where it is read, with a message naming
 * what is wrong, rather than half-applied into a run that produces plausible numbers. Each
 * case therefore checks both that the input was refused and that the reason names the
 * offending key.
 */

#include "ns3/subghz-fhss-link-table.h"
#include "ns3/subghz-fhss-parameter-table.h"
#include "ns3/subghz-fhss-profiles.h"
#include "ns3/test.h"

#include <string>

using namespace ns3;

namespace
{

/** A radio table with every required parameter, to be spoiled one line at a time. */
std::string
GoodRadio(const std::string& extra = "", const std::string& header = "")
{
    return "@table_id = radio-nominal-0\n"
           "@table_kind = radio\n"
           "@calibrated = false\n" +
           header +
           "modem_rate_bps = 1250000 : datasheet\n"
           "rx_sensitivity_dbm = -95 : datasheet\n"
           "tx_power_dbm = 30 : profile\n"
           "frame_error_at_sensitivity = 0.01 : nominal\n"
           "frame_error_slope_db = 2.5 : nominal\n"
           "phy_overhead = 1.2ms : nominal\n"
           "ack = 400us : nominal\n"
           "mac_overhead_bytes = 18 : datasheet\n" +
           extra;
}

std::string
GoodMac(const std::string& extra = "")
{
    return "@table_id = mac-default-0\n"
           "@table_kind = mac\n"
           "medium_access = 3ms : nominal\n"
           "max_attempts = 8 : profile\n"
           "queue_packets = 40 : profile\n"
           "fragment_threshold_bytes = 776 : profile\n" +
           extra;
}

std::string
GoodSchedule(const std::string& extra = "")
{
    return "@table_id = schedule-nominal-0\n"
           "@table_kind = schedule\n"
           "channel_lower_edge_hz = 902000000 : datasheet\n"
           "channel_spacing_hz = 200000 : datasheet\n"
           "channel_count = 25 : datasheet\n"
           "occupied_bandwidth_hz = 180000 : datasheet\n"
           "hop_set = 4, 9, 1 : profile\n"
           "dwell = 100ms : profile\n" +
           extra;
}

} // namespace

/**
 * \ingroup subghz-fhss-test
 * Syntax and header rules of a parameter table.
 */
class ParameterTableTestCase : public TestCase
{
  public:
    ParameterTableTestCase()
        : TestCase("A parameter table carries origins and refuses what it cannot apply")
    {
    }

  private:
    /** Asserts that \p text is refused and that the reason mentions \p mentions. */
    void Refused(const std::string& text, const std::string& mentions, const std::string& why)
    {
        SubGhzFhssParameterTable table;
        std::string error;
        NS_TEST_ASSERT_MSG_EQ(SubGhzFhssParameterTable::TryFromText(text, "t", &table, &error),
                              false,
                              why);
        NS_TEST_EXPECT_MSG_EQ(error.find(mentions) != std::string::npos,
                              true,
                              "the reason should name `" << mentions << "`, and says: " << error);
    }

    void DoRun() override
    {
        // A well-formed table parses, keeps its identity, and reports each origin.
        SubGhzFhssParameterTable table;
        std::string error;
        NS_TEST_ASSERT_MSG_EQ(
            SubGhzFhssParameterTable::TryFromText(GoodRadio(), "radio", &table, &error),
            true,
            "a complete radio table should parse, and says: " << error);
        NS_TEST_EXPECT_MSG_EQ(table.Id(), "radio-nominal-0", "identifier is read");
        NS_TEST_EXPECT_MSG_EQ(table.Kind(), "radio", "kind is read");
        NS_TEST_EXPECT_MSG_EQ(table.Calibration() == SubGhzFhssCalibration::NONE,
                              true,
                              "`false` means not calibrated");
        NS_TEST_EXPECT_MSG_EQ(table.OriginOf("tx_power_dbm") == SubGhzFhssOrigin::PROFILE,
                              true,
                              "origin travels with the value");
        NS_TEST_EXPECT_MSG_EQ(table.Names().size(), 8u, "every parameter line is kept");

        // Comments and blank lines are not parameters.
        NS_TEST_ASSERT_MSG_EQ(SubGhzFhssParameterTable::TryFromText(
                                  "# a comment\n\n@table_id = t\n@table_kind = radio\n"
                                  "tx_power_dbm = 30 : profile # trailing comment\n",
                                  "t",
                                  &table,
                                  &error),
                              true,
                              "comments and blank lines are skipped, and says: " << error);
        NS_TEST_EXPECT_MSG_EQ(table.Raw("tx_power_dbm"), "30", "a trailing comment is not value");

        // Typed readers, including a time that must carry its unit.
        SubGhzFhssParameterTable radio;
        NS_TEST_ASSERT_MSG_EQ(
            SubGhzFhssParameterTable::TryFromText(GoodRadio(), "radio", &radio, &error),
            true,
            "fixture parses");
        Time ack;
        NS_TEST_ASSERT_MSG_EQ(radio.TryTime("ack", &ack, &error), true, "a time reads");
        NS_TEST_EXPECT_MSG_EQ(ack, MicroSeconds(400), "400us is read as 400 microseconds");
        double missing = 0;
        NS_TEST_EXPECT_MSG_EQ(radio.TryDoubleOr("required_sinr_db", 7.5, &missing, &error),
                              true,
                              "an absent optional parameter yields its fallback");
        NS_TEST_EXPECT_MSG_EQ(missing, 7.5, "the fallback is the one given");

        // Rejections. Each must name what is wrong.
        Refused("@table_id = t\n@table_kind = radio\nnonsense\n",
                "nonsense",
                "a line that is not `key = value` is refused");
        Refused("@table_id = t\n@table_kind = radio\ntx_power_dbm = 30\n",
                "tx_power_dbm",
                "a parameter without a declared origin is refused");
        Refused("@table_id = t\n@table_kind = radio\ntx_power_dbm = 30 : guesswork\n",
                "guesswork",
                "an origin that is not one of the four is refused");
        Refused("@table_id = t\n@table_kind = radio\ntx_power_dbm = 30 : profile\n"
                "tx_power_dbm = 31 : profile\n",
                "twice",
                "the same parameter given twice is refused");
        Refused("@table_id = t\n@table_kind = radio\n@table_colour = blue\n",
                "@table_colour",
                "an unknown table key is refused rather than ignored");
        Refused("@table_kind = radio\ntx_power_dbm = 30 : profile\n",
                "@table_id",
                "a table that does not name itself is refused");
        Refused("@table_id = t\ntx_power_dbm = 30 : profile\n",
                "@table_kind",
                "a table that does not say what it is is refused");
        Refused("@table_id = t\n@table_kind = radio\n@calibrated = sort-of\n",
                "@calibrated",
                "a calibration mark outside the three words is refused");
        Refused("@table_id = t\n@table_kind = radio\n@envelope.modem_rate_bps = 1000000\n",
                "envelope",
                "an envelope with one bound is refused");
        Refused("@table_id = t\n@table_kind = radio\n@envelope.modem_rate_bps = 2 1\n",
                "reversed",
                "an envelope with its bounds reversed is refused");

        // A time without a unit is ambiguous by a factor of a thousand, so it is refused.
        SubGhzFhssParameterTable bare;
        NS_TEST_ASSERT_MSG_EQ(SubGhzFhssParameterTable::TryFromText(
                                  "@table_id = t\n@table_kind = radio\nack = 400 : nominal\n",
                                  "t",
                                  &bare,
                                  &error),
                              true,
                              "the table itself is well formed");
        Time unused;
        NS_TEST_EXPECT_MSG_EQ(bare.TryTime("ack", &unused, &error),
                              false,
                              "a bare number is not a time");
        NS_TEST_EXPECT_MSG_EQ(error.find("unit") != std::string::npos,
                              true,
                              "the reason should ask for a unit, and says: " << error);
    }
};

/**
 * \ingroup subghz-fhss-test
 * The three behaviour profiles, and the values each of them refuses.
 */
class ProfilesTestCase : public TestCase
{
  public:
    ProfilesTestCase()
        : TestCase("Radio, MAC and schedule profiles refuse a table they cannot apply")
    {
    }

  private:
    /** Parses \p text, which must be well formed, into \p out. */
    void Parse(const std::string& text, SubGhzFhssParameterTable* out)
    {
        std::string error;
        NS_TEST_ASSERT_MSG_EQ(SubGhzFhssParameterTable::TryFromText(text, "t", out, &error),
                              true,
                              "fixture should parse, and says: " << error);
    }

    template <typename Profile>
    void Refused(const std::string& text, const std::string& mentions, const std::string& why)
    {
        SubGhzFhssParameterTable table;
        Parse(text, &table);
        Profile profile;
        std::string error;
        NS_TEST_ASSERT_MSG_EQ(Profile::TryFromTable(table, &profile, &error), false, why);
        NS_TEST_EXPECT_MSG_EQ(error.find(mentions) != std::string::npos,
                              true,
                              "the reason should name `" << mentions << "`, and says: " << error);
    }

    void DoRun() override
    {
        std::string error;

        // Radio: a complete table applies, and the values arrive as written.
        SubGhzFhssParameterTable table;
        Parse(GoodRadio(), &table);
        SubGhzFhssRadioProfile radio;
        NS_TEST_ASSERT_MSG_EQ(SubGhzFhssRadioProfile::TryFromTable(table, &radio, &error),
                              true,
                              "a complete radio table applies, and says: " << error);
        NS_TEST_EXPECT_MSG_EQ(radio.modemRateBps, 1250000.0, "rate is read");
        NS_TEST_EXPECT_MSG_EQ(radio.phyOverhead, MicroSeconds(1200), "1.2ms is read");
        NS_TEST_EXPECT_MSG_EQ(radio.requiredSinrDb, 0.0, "an absent optional defaults");
        NS_TEST_EXPECT_MSG_EQ(radio.tableId, "radio-nominal-0", "the table identifier travels");

        Refused<SubGhzFhssRadioProfile>(GoodMac(),
                                        "kind",
                                        "a radio profile refuses a table of another kind");
        Refused<SubGhzFhssRadioProfile>(GoodRadio("hop_set = 1 : profile\n"),
                                        "hop_set",
                                        "a parameter of another kind of table is refused");
        Refused<SubGhzFhssRadioProfile>(GoodRadio("future_knob = 7 : nominal\n"),
                                        "future_knob",
                                        "a parameter this version does not implement is refused");
        Refused<SubGhzFhssRadioProfile>(
            "@table_id = t\n@table_kind = radio\nmodem_rate_bps = 1 : datasheet\n",
            "missing",
            "a table missing a required parameter is refused");
        Refused<SubGhzFhssRadioProfile>(GoodRadio("", "@envelope.modem_rate_bps = 100000 500000\n"),
                                        "envelope",
                                        "a value outside its own declared envelope is refused");

        // A zero-width error transition is a step, which no receiver has.
        {
            std::string spoiled = GoodRadio();
            const std::string from = "frame_error_slope_db = 2.5";
            spoiled.replace(spoiled.find(from), from.size(), "frame_error_slope_db = 0");
            Refused<SubGhzFhssRadioProfile>(spoiled,
                                            "frame_error_slope_db",
                                            "a zero transition width is refused");
        }

        // MAC.
        SubGhzFhssParameterTable macTable;
        Parse(GoodMac(), &macTable);
        SubGhzFhssMacProfile mac;
        NS_TEST_ASSERT_MSG_EQ(SubGhzFhssMacProfile::TryFromTable(macTable, &mac, &error),
                              true,
                              "a complete MAC table applies, and says: " << error);
        NS_TEST_EXPECT_MSG_EQ(mac.concatenationQueue, 1u, "concatenation is off by default");
        NS_TEST_EXPECT_MSG_EQ(mac.staleTimeout, Time(), "no stale timeout means no discard");

        Refused<SubGhzFhssMacProfile>(GoodMac("concatenation_queue = 4 : profile\n"),
                                      "concatenation_max_bytes",
                                      "concatenation with no byte budget could form no batch");
        Refused<SubGhzFhssMacProfile>(GoodMac("relay_slotted = true : profile\n"),
                                      "relay_slot_offsets",
                                      "slotted relaying with no offsets gives no opportunity");
        Refused<SubGhzFhssMacProfile>(
            GoodMac("relay_delay_min = 20ms : nominal\nrelay_delay_max = 10ms : nominal\n"),
            "interval",
            "a relay delay whose bounds cross is refused");

        // Schedule.
        SubGhzFhssParameterTable scheduleTable;
        Parse(GoodSchedule(), &scheduleTable);
        SubGhzFhssScheduleProfile schedule;
        NS_TEST_ASSERT_MSG_EQ(
            SubGhzFhssScheduleProfile::TryFromTable(scheduleTable, &schedule, &error),
            true,
            "a complete schedule table applies, and says: " << error);
        NS_TEST_EXPECT_MSG_EQ(schedule.hopSet.size(), 3u, "the hop set is read in order");
        NS_TEST_EXPECT_MSG_EQ(schedule.hopSet[1], 9u, "and keeps that order");
        NS_TEST_EXPECT_MSG_EQ(schedule.dwellPhase, Time(), "phase defaults to zero");

        Refused<SubGhzFhssScheduleProfile>(GoodSchedule("dwell_phase = 100ms : profile\n"),
                                           "dwell_phase",
                                           "a phase equal to the dwell is refused");
        Refused<SubGhzFhssScheduleProfile>(GoodSchedule("synthesiser_guard = 100ms : nominal\n"),
                                           "synthesiser_guard",
                                           "a guard as long as the dwell leaves no room to send");
        {
            std::string spoiled = GoodSchedule();
            const std::string from = "hop_set = 4, 9, 1";
            spoiled.replace(spoiled.find(from), from.size(), "hop_set = 4, 30");
            Refused<SubGhzFhssScheduleProfile>(spoiled,
                                               "30",
                                               "a hop outside the channel plan is refused");
        }
        Refused<SubGhzFhssScheduleProfile>(GoodSchedule("excluded_channels = 9 : profile\n"),
                                           "9",
                                           "a channel both hopped and excluded is refused");
    }
};

/**
 * \ingroup subghz-fhss-test
 * The link table: directed entries, each with an origin.
 */
class LinkTableTestCase : public TestCase
{
  public:
    LinkTableTestCase()
        : TestCase("A link table reads directed per-pair levels with their origins")
    {
    }

  private:
    void Refused(const std::string& text, const std::string& mentions, const std::string& why)
    {
        SubGhzFhssParameterTable table;
        std::string error;
        NS_TEST_ASSERT_MSG_EQ(SubGhzFhssParameterTable::TryFromText(text, "t", &table, &error),
                              true,
                              "fixture should parse, and says: " << error);
        SubGhzFhssLinkTable links;
        NS_TEST_ASSERT_MSG_EQ(SubGhzFhssLinkTable::TryFromTable(table, &links, &error), false, why);
        NS_TEST_EXPECT_MSG_EQ(error.find(mentions) != std::string::npos,
                              true,
                              "the reason should name `" << mentions << "`, and says: " << error);
    }

    void DoRun() override
    {
        const std::string good = "@table_id = links-example-0\n"
                                 "@table_kind = links\n"
                                 "@quantity = rx_level_dbm\n"
                                 "@calibrated = true\n"
                                 "link.a-ap.a-r1 = -65 : calibrated\n"
                                 "link.a-r1.a-ap = -66 : calibrated\n"
                                 "link.a-ap.a-e1 = -78 : nominal\n";

        SubGhzFhssParameterTable table;
        std::string error;
        NS_TEST_ASSERT_MSG_EQ(SubGhzFhssParameterTable::TryFromText(good, "links", &table, &error),
                              true,
                              "the fixture parses, and says: " << error);
        SubGhzFhssLinkTable links;
        NS_TEST_ASSERT_MSG_EQ(SubGhzFhssLinkTable::TryFromTable(table, &links, &error),
                              true,
                              "a well-formed link table applies, and says: " << error);

        NS_TEST_EXPECT_MSG_EQ(links.Size(), 3u, "every entry is kept");
        NS_TEST_EXPECT_MSG_EQ(links.Devices().size(), 3u, "devices are collected from the keys");
        NS_TEST_EXPECT_MSG_EQ(links.Value("a-ap", "a-r1"), -65.0, "the entry is read");

        // Directed: the reverse entry is its own value, and reciprocity is not assumed.
        NS_TEST_EXPECT_MSG_EQ(links.Value("a-r1", "a-ap"), -66.0, "the reverse entry differs");
        NS_TEST_EXPECT_MSG_EQ(links.Has("a-e1", "a-ap"),
                              false,
                              "an unstated direction is absent, not mirrored");
        NS_TEST_EXPECT_MSG_EQ(links.OriginOf("a-ap", "a-e1") == SubGhzFhssOrigin::NOMINAL,
                              true,
                              "a measured entry and an assumed one stay distinguishable");

        Refused("@table_id = t\n@table_kind = links\nlink.a.b = -65 : nominal\n",
                "@quantity",
                "a link table that does not say what it measures is refused");
        Refused("@table_id = t\n@table_kind = links\n@quantity = vibes\n"
                "link.a.b = -65 : nominal\n",
                "vibes",
                "an unknown quantity is refused");
        Refused("@table_id = t\n@table_kind = links\n@quantity = loss_db\n"
                "tx_power_dbm = 30 : profile\n",
                "tx_power_dbm",
                "a parameter that is not a link entry is refused");
        Refused("@table_id = t\n@table_kind = links\n@quantity = loss_db\n"
                "link.a = 3 : nominal\n",
                "link.a",
                "an entry naming one device is refused");
        Refused("@table_id = t\n@table_kind = links\n@quantity = loss_db\n"
                "link.a.b.c = 3 : nominal\n",
                "dot",
                "an entry naming three devices is refused");
        Refused("@table_id = t\n@table_kind = links\n@quantity = loss_db\n"
                "link.a.a = 3 : nominal\n",
                "itself",
                "a device paired with itself is refused");
        Refused("@table_id = t\n@table_kind = links\n@quantity = loss_db\n",
                "no link entries",
                "an empty link table is refused");
    }
};

/**
 * \ingroup subghz-fhss-test
 * Test suite of the input layer.
 */
class SubGhzFhssInputsTestSuite : public TestSuite
{
  public:
    SubGhzFhssInputsTestSuite()
        : TestSuite("subghz-fhss-inputs", Type::UNIT)
    {
        AddTestCase(new ParameterTableTestCase, TestCase::Duration::QUICK);
        AddTestCase(new ProfilesTestCase, TestCase::Duration::QUICK);
        AddTestCase(new LinkTableTestCase, TestCase::Duration::QUICK);
    }
};

static SubGhzFhssInputsTestSuite g_subGhzFhssInputsTestSuite;
