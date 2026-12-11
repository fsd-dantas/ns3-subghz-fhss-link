/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Tests of the topology descriptor and its validator.
 *
 * Parsing and validation are separate questions and are tested separately. A descriptor
 * may be perfectly well formed and still unbuildable — it can name a device class nobody
 * has defined, or put a parent in another network — so the validator is checked against
 * what the environment provides, and is required to report *every* problem rather than
 * stopping at the first.
 */

#include "ns3/subghz-fhss-link-table.h"
#include "ns3/subghz-fhss-parameter-table.h"
#include "ns3/subghz-fhss-topology.h"
#include "ns3/test.h"

#include <string>
#include <vector>

using namespace ns3;

namespace
{

/** A runnable one-link descriptor, with levels from a propagation model. */
std::string
OneLink(const std::string& extra = "")
{
    return "@schema_version = 1\n"
           "@descriptor_id = example-one-link\n"
           "network.net-a.schedule = schedule-nominal-0\n"
           "network.net-a.coordinator = ap\n"
           "device.ap.network = net-a\n"
           "device.ap.role = coordinator\n"
           "device.ap.class = radio-nominal-0\n"
           "device.ap.position = 0 0 10\n"
           "device.e1.network = net-a\n"
           "device.e1.role = endpoint\n"
           "device.e1.parent = ap\n"
           "device.e1.class = radio-nominal-0\n"
           "device.e1.position = 1200 0 4\n"
           "levels.source = propagation\n"
           "levels.model = log-distance\n"
           "mac = mac-default-0\n" +
           extra;
}

/** What the environment provides for the descriptor above. */
SubGhzFhssTopologyRequirements
Provided()
{
    SubGhzFhssTopologyRequirements r;
    r.radioClasses = {"radio-nominal-0"};
    r.schedules = {"schedule-nominal-0"};
    r.macProfiles = {"mac-default-0"};
    return r;
}

bool
Mentions(const std::vector<std::string>& problems, const std::string& needle)
{
    for (const std::string& problem : problems)
    {
        if (problem.find(needle) != std::string::npos)
        {
            return true;
        }
    }
    return false;
}

std::string
Joined(const std::vector<std::string>& problems)
{
    std::string out;
    for (const std::string& problem : problems)
    {
        out += "\n  - " + problem;
    }
    return out.empty() ? " (none)" : out;
}

} // namespace

/**
 * \ingroup subghz-fhss-test
 * Syntax of a descriptor.
 */
class TopologyParseTestCase : public TestCase
{
  public:
    TopologyParseTestCase()
        : TestCase("A descriptor reads a shape and refuses what it cannot express")
    {
    }

  private:
    void Refused(const std::string& text, const std::string& mentions, const std::string& why)
    {
        SubGhzFhssTopologyDescriptor d;
        std::string error;
        NS_TEST_ASSERT_MSG_EQ(SubGhzFhssTopologyDescriptor::TryFromText(text, "d", &d, &error),
                              false,
                              why);
        NS_TEST_EXPECT_MSG_EQ(error.find(mentions) != std::string::npos,
                              true,
                              "the reason should name `" << mentions << "`, and says: " << error);
    }

    void DoRun() override
    {
        SubGhzFhssTopologyDescriptor d;
        std::string error;
        NS_TEST_ASSERT_MSG_EQ(SubGhzFhssTopologyDescriptor::TryFromText(OneLink(), "d", &d, &error),
                              true,
                              "a one-link descriptor should parse, and says: " << error);

        NS_TEST_EXPECT_MSG_EQ(d.descriptorId, "example-one-link", "the descriptor names itself");
        NS_TEST_EXPECT_MSG_EQ(d.devices.size(), 2u, "both devices are read");
        NS_TEST_EXPECT_MSG_EQ(d.devices[0].id, "ap", "declaration order is kept");
        NS_TEST_EXPECT_MSG_EQ(d.devices[0].role == SubGhzFhssRole::COORDINATOR,
                              true,
                              "the role is read");
        NS_TEST_EXPECT_MSG_EQ(d.devices[1].position[0], 1200.0, "a position is read");
        NS_TEST_EXPECT_MSG_EQ(d.devices[1].hasPosition, true, "and recorded as present");
        NS_TEST_EXPECT_MSG_EQ(d.levelSource == SubGhzFhssLevelSourceKind::PROPAGATION,
                              true,
                              "the level source is read");
        NS_TEST_EXPECT_MSG_EQ(d.ChildrenOf("ap").size(), 1u, "children are found by parent");
        NS_TEST_EXPECT_MSG_EQ(d.Find("nobody") == nullptr, true, "an absent device is absent");

        // A descriptor states what to build; it measures nothing, so it has no provenance.
        Refused(OneLink("device.e1.class = radio-nominal-0 : datasheet\n"),
                "origin",
                "an origin on a descriptor line is refused");

        Refused(OneLink("device.e1.colour = blue\n"),
                "colour",
                "an unknown device field is refused");
        Refused(OneLink("network.net-a.colour = blue\n"),
                "colour",
                "an unknown network field is refused");
        Refused(OneLink("orbit = geostationary\n"),
                "orbit",
                "an unknown descriptor key is refused");
        Refused(OneLink("device.e1.role = overlord\n"),
                "overlord",
                "a role outside the three is refused");
        Refused(OneLink("device.e1.mobility = teleport\n"),
                "teleport",
                "a mobility model outside the two is refused");
        Refused(OneLink("device.e1.position = 1 2\n"),
                "three coordinates",
                "a position of two coordinates is refused");
        Refused(OneLink("device.e1 = something\n"),
                "device.e1",
                "a device key without a field is refused");
        Refused(OneLink("levels.source = telepathy\n"),
                "telepathy",
                "an unknown level source is refused");

        Refused("@descriptor_id = d\nlevels.source = propagation\n",
                "@schema_version",
                "a descriptor without a schema version is refused");
        Refused("@schema_version = 7\n@descriptor_id = d\nlevels.source = propagation\n",
                "7",
                "a schema version this module does not read is refused");
        Refused("@schema_version = 1\nlevels.source = propagation\n",
                "@descriptor_id",
                "a descriptor that does not name itself is refused");
        Refused("@schema_version = 1\n@descriptor_id = d\n",
                "levels.source",
                "a descriptor that does not say where levels come from is refused");
    }
};

/**
 * \ingroup subghz-fhss-test
 * What makes a well-formed descriptor unbuildable.
 */
class TopologyValidateTestCase : public TestCase
{
  public:
    TopologyValidateTestCase()
        : TestCase("The validator reports every reason a descriptor cannot be built")
    {
    }

  private:
    /** Parses \p text and validates it, returning the problems found. */
    std::vector<std::string> Problems(const std::string& text,
                                      const SubGhzFhssTopologyRequirements& requirements)
    {
        SubGhzFhssTopologyDescriptor d;
        std::string error;
        std::vector<std::string> problems;
        if (!SubGhzFhssTopologyDescriptor::TryFromText(text, "d", &d, &error))
        {
            problems.push_back("did not parse: " + error);
            return problems;
        }
        SubGhzFhssValidateTopology(d, requirements, &problems);
        return problems;
    }

    void Rejects(const std::string& text, const std::string& mentions, const std::string& why)
    {
        const std::vector<std::string> problems = Problems(text, Provided());
        NS_TEST_EXPECT_MSG_EQ(Mentions(problems, mentions),
                              true,
                              why << "; expected a problem naming `" << mentions
                                  << "`, and found:" << Joined(problems));
    }

    void DoRun() override
    {
        // The reference descriptor is buildable against what the environment provides.
        const std::vector<std::string> none = Problems(OneLink(), Provided());
        NS_TEST_ASSERT_MSG_EQ(
            none.empty(),
            true,
            "a complete descriptor should have no problems, and has:" << Joined(none));

        // Naming something the environment does not define.
        Rejects(OneLink("device.e1.class = radio-exotic\n"),
                "radio-exotic",
                "a device class no profile defines");
        Rejects(OneLink("network.net-a.schedule = schedule-exotic\n"),
                "schedule-exotic",
                "a schedule no profile defines");
        Rejects(OneLink("mac = mac-exotic\n"), "mac-exotic", "a MAC profile that does not exist");

        // The network and its coordinator.
        Rejects(OneLink("network.net-b.schedule = schedule-nominal-0\n"),
                "no coordinator",
                "a network with no coordinator");
        Rejects(OneLink("device.e1.role = coordinator\n"),
                "coordinators",
                "two coordinators in one network");
        Rejects(OneLink("network.net-a.coordinator = e1\n"),
                "whose role is",
                "a coordinator whose role says otherwise");
        Rejects(OneLink("network.net-a.coordinator = ghost\n"),
                "ghost",
                "a coordinator that is not a device");

        // The parent relation.
        Rejects(OneLink("device.e1.parent = ghost\n"), "ghost", "a parent that is not a device");
        Rejects(OneLink("device.e1.parent = e1\n"), "own parent", "a device parented to itself");
        Rejects(OneLink("device.ap.parent = e1\n"),
                "forwards for others",
                "a coordinator with a parent");
        Rejects("@schema_version = 1\n@descriptor_id = d\n"
                "network.net-a.schedule = schedule-nominal-0\n"
                "network.net-a.coordinator = ap\n"
                "device.ap.network = net-a\ndevice.ap.role = coordinator\n"
                "device.ap.class = radio-nominal-0\ndevice.ap.position = 0 0 10\n"
                "device.e1.network = net-a\ndevice.e1.role = endpoint\n"
                "device.e1.parent = ap\ndevice.e1.class = radio-nominal-0\n"
                "device.e1.position = 10 0 4\n"
                "device.e2.network = net-a\ndevice.e2.role = endpoint\n"
                "device.e2.parent = e1\ndevice.e2.class = radio-nominal-0\n"
                "device.e2.position = 20 0 4\n"
                "levels.source = propagation\nlevels.model = log-distance\nmac = mac-default-0\n",
                "forwards nothing",
                "an endpoint used as a parent");

        // A cycle would never terminate when a frame is forwarded.
        Rejects("@schema_version = 1\n@descriptor_id = d\n"
                "network.net-a.schedule = schedule-nominal-0\n"
                "network.net-a.coordinator = ap\n"
                "device.ap.network = net-a\ndevice.ap.role = coordinator\n"
                "device.ap.class = radio-nominal-0\ndevice.ap.position = 0 0 10\n"
                "device.r1.network = net-a\ndevice.r1.role = relay\n"
                "device.r1.parent = r2\ndevice.r1.class = radio-nominal-0\n"
                "device.r1.position = 10 0 8\n"
                "device.r2.network = net-a\ndevice.r2.role = relay\n"
                "device.r2.parent = r1\ndevice.r2.class = radio-nominal-0\n"
                "device.r2.position = 20 0 8\n"
                "levels.source = propagation\nlevels.model = log-distance\nmac = mac-default-0\n",
                "cycle",
                "a cycle in the parent relation");

        // Levels.
        Rejects("@schema_version = 1\n@descriptor_id = d\n"
                "network.net-a.schedule = schedule-nominal-0\n"
                "network.net-a.coordinator = ap\n"
                "device.ap.network = net-a\ndevice.ap.role = coordinator\n"
                "device.ap.class = radio-nominal-0\n"
                "device.e1.network = net-a\ndevice.e1.role = endpoint\n"
                "device.e1.parent = ap\ndevice.e1.class = radio-nominal-0\n"
                "levels.source = propagation\nlevels.model = log-distance\nmac = mac-default-0\n",
                "no position",
                "a propagation source with a device that has no position");
        Rejects(OneLink("device.e1.mobility = constant-velocity\n"),
                "no velocity",
                "constant velocity with no velocity declared");

        {
            // A table source needs the table, and needs both directions of every hop,
            // because the model acknowledges and so transmits each way.
            std::string text = OneLink();
            const std::string from = "levels.source = propagation\nlevels.model = log-distance\n";
            const std::size_t at = text.find(from);
            text.replace(at, from.size(), "levels.source = table\nlevels.table = links-0\n");

            SubGhzFhssTopologyRequirements bare = Provided();
            std::vector<std::string> problems = Problems(text, bare);
            NS_TEST_EXPECT_MSG_EQ(
                Mentions(problems, "no link table"),
                true,
                "a table source with no table provided; found:" << Joined(problems));

            SubGhzFhssParameterTable raw;
            std::string error;
            NS_TEST_ASSERT_MSG_EQ(
                SubGhzFhssParameterTable::TryFromText("@table_id = links-0\n@table_kind = links\n"
                                                      "@quantity = rx_level_dbm\n"
                                                      "link.e1.ap = -70 : calibrated\n",
                                                      "links",
                                                      &raw,
                                                      &error),
                true,
                "link fixture parses, and says: " << error);
            SubGhzFhssLinkTable links;
            NS_TEST_ASSERT_MSG_EQ(SubGhzFhssLinkTable::TryFromTable(raw, &links, &error),
                                  true,
                                  "link fixture applies, and says: " << error);

            SubGhzFhssTopologyRequirements withLinks = Provided();
            withLinks.links = &links;
            problems = Problems(text, withLinks);
            NS_TEST_EXPECT_MSG_EQ(
                Mentions(problems, "acknowledgement travels the other way"),
                true,
                "one direction present and the other missing; found:" << Joined(problems));

            // Mobility cannot be served by a table, which does not vary with position.
            problems = Problems(text + "device.e1.mobility = constant-velocity\n"
                                       "device.e1.velocity = 3 0 0\n",
                                withLinks);
            NS_TEST_EXPECT_MSG_EQ(
                Mentions(problems, "cannot vary with position"),
                true,
                "a moving device under a tabulated source; found:" << Joined(problems));
        }

        // Declaring two sources of levels is refused rather than resolved by precedence.
        Rejects(OneLink("levels.table = links-0\n"),
                "one source of levels, not two",
                "both a table and a propagation model");

        // Every problem is reported, not only the first.
        const std::vector<std::string> many =
            Problems(OneLink("device.e1.class = radio-exotic\nmac = mac-exotic\n"), Provided());
        NS_TEST_EXPECT_MSG_EQ(
            many.size() >= 2,
            true,
            "two independent mistakes should both be reported, and gave:" << Joined(many));
    }
};

/**
 * \ingroup subghz-fhss-test
 * Test suite of the topology layer.
 */
class SubGhzFhssTopologyTestSuite : public TestSuite
{
  public:
    SubGhzFhssTopologyTestSuite()
        : TestSuite("subghz-fhss-topology", Type::UNIT)
    {
        AddTestCase(new TopologyParseTestCase, TestCase::Duration::QUICK);
        AddTestCase(new TopologyValidateTestCase, TestCase::Duration::QUICK);
    }
};

static SubGhzFhssTopologyTestSuite g_subGhzFhssTopologyTestSuite;
