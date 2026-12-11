/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * The shape of a network, as data.
 *
 * A descriptor names the networks, the devices, which device class each one is, who
 * forwards for whom, and where the receive levels come from. Nothing in the model is
 * written against a particular shape: anything a valid descriptor can express is a
 * scenario the model can run, which is what makes the question of whether it is *valid*
 * over unseen shapes an empirical one rather than a design claim (see
 * docs/hypotheses.md, H3).
 *
 * A descriptor carries no provenance. It is a statement of what to build, not a
 * measurement of anything, so an origin on one of its lines is refused — the reverse of
 * the rule a parameter table enforces.
 *
 *   @schema_version = 1
 *   @descriptor_id  = example-one-link
 *
 *   network.net-a.schedule    = schedule-nominal-0
 *   network.net-a.coordinator = ap
 *
 *   device.ap.network  = net-a
 *   device.ap.role     = coordinator
 *   device.ap.class    = radio-nominal-0
 *   device.ap.position = 0 0 10
 *
 *   device.e1.network  = net-a
 *   device.e1.role     = endpoint
 *   device.e1.parent   = ap
 *   device.e1.class    = radio-nominal-0
 *   device.e1.position = 1200 0 4
 *
 *   levels.source = propagation
 *   levels.model  = log-distance
 *   mac           = mac-default-0
 */

#ifndef SUBGHZ_FHSS_TOPOLOGY_H
#define SUBGHZ_FHSS_TOPOLOGY_H

#include "subghz-fhss-link-table.h"
#include "subghz-fhss-text-input.h"

#include <cstdint>
#include <set>
#include <string>
#include <vector>

namespace ns3
{

/** \ingroup subghz-fhss  What a device does in its network. */
enum class SubGhzFhssRole
{
    COORDINATOR, //!< Coordinates access for its network; exactly one per network
    RELAY,       //!< Receives a whole frame and transmits it onward
    ENDPOINT,    //!< Originates and consumes, forwards nothing
};

/** Name of a role, as it is written in a descriptor. */
std::string SubGhzFhssRoleName(SubGhzFhssRole role);

/** \ingroup subghz-fhss  Where receive levels come from. */
enum class SubGhzFhssLevelSourceKind
{
    TABLE,       //!< A link table; positions are not used
    PROPAGATION, //!< A propagation model over device positions
};

/** \ingroup subghz-fhss  How a device moves, if at all. */
enum class SubGhzFhssMobilityKind
{
    STATIC,
    CONSTANT_VELOCITY,
};

/** \ingroup subghz-fhss  One device of a descriptor. */
struct SubGhzFhssDeviceSpec
{
    std::string id;
    std::string network;
    std::string deviceClass; //!< Names a radio profile
    std::string parent;      //!< Empty for a coordinator
    SubGhzFhssRole role{SubGhzFhssRole::ENDPOINT};
    bool hasPosition{false};
    double position[3]{0, 0, 0}; //!< Metres
    SubGhzFhssMobilityKind mobility{SubGhzFhssMobilityKind::STATIC};
    double velocity[3]{0, 0, 0}; //!< Metres per second
};

/** \ingroup subghz-fhss  One network of a descriptor. */
struct SubGhzFhssNetworkSpec
{
    std::string id;
    std::string schedule;    //!< Names a schedule profile
    std::string coordinator; //!< Device identifier
};

/**
 * \ingroup subghz-fhss
 *
 * A whole scenario shape. Parsing accepts anything syntactically well formed; whether it
 * is *runnable* is a separate question, answered by SubGhzFhssValidateTopology against
 * what the environment actually provides.
 */
struct SubGhzFhssTopologyDescriptor
{
    uint32_t schemaVersion{0};
    std::string descriptorId;
    std::vector<SubGhzFhssNetworkSpec> networks;
    std::vector<SubGhzFhssDeviceSpec> devices;

    SubGhzFhssLevelSourceKind levelSource{SubGhzFhssLevelSourceKind::PROPAGATION};
    std::string levelTable;       //!< Table identifier, when the source is a table
    std::string propagationModel; //!< Model name, when the source is propagation
    std::string mac;              //!< Names a medium-access profile

    static bool TryFromText(const std::string& text,
                            const std::string& name,
                            SubGhzFhssTopologyDescriptor* out,
                            std::string* error);
    static SubGhzFhssTopologyDescriptor FromFile(const std::string& path);

    /** The device with this identifier, or nullptr. */
    const SubGhzFhssDeviceSpec* Find(const std::string& id) const;

    /** The network with this identifier, or nullptr. */
    const SubGhzFhssNetworkSpec* FindNetwork(const std::string& id) const;

    /** Identifiers of the devices whose parent is \p id. */
    std::vector<std::string> ChildrenOf(const std::string& id) const;
};

/**
 * \ingroup subghz-fhss
 *
 * What the environment offers a descriptor: the tables that exist, and the levels that are
 * available. Validation is against this, because a descriptor naming a device class nobody
 * has defined is well formed and still unbuildable.
 */
struct SubGhzFhssTopologyRequirements
{
    std::set<std::string> radioClasses;
    std::set<std::string> schedules;
    std::set<std::string> macProfiles;
    const SubGhzFhssLinkTable* links{nullptr}; //!< Needed when the source is a table
};

/**
 * Collects every reason \p descriptor cannot be built.
 *
 * Every problem is reported, not only the first: a descriptor with four mistakes should
 * take one run to fix, not four. A descriptor for which this returns no problems is
 * runnable, which is the entire purpose of the object.
 *
 * \param descriptor the shape
 * \param requirements what exists to build it from
 * \param problems appended to, one message per problem, each naming the offending input
 * \return true when there are no problems
 */
bool SubGhzFhssValidateTopology(const SubGhzFhssTopologyDescriptor& descriptor,
                                const SubGhzFhssTopologyRequirements& requirements,
                                std::vector<std::string>* problems);

} // namespace ns3

#endif /* SUBGHZ_FHSS_TOPOLOGY_H */
