/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "subghz-fhss-topology.h"

#include "ns3/abort.h"

#include <algorithm>
#include <map>
#include <sstream>

namespace ns3
{

namespace
{

void
Fault(std::string* error, const std::string& name, std::size_t line, const std::string& what)
{
    if (error)
    {
        std::ostringstream os;
        os << name << ":" << line << ": " << what;
        *error = os.str();
    }
}

bool
RoleFromName(const std::string& s, SubGhzFhssRole* out)
{
    if (s == "coordinator")
    {
        *out = SubGhzFhssRole::COORDINATOR;
        return true;
    }
    if (s == "relay")
    {
        *out = SubGhzFhssRole::RELAY;
        return true;
    }
    if (s == "endpoint")
    {
        *out = SubGhzFhssRole::ENDPOINT;
        return true;
    }
    return false;
}

/** Splits `prefix.subject.field`; false when the shape does not match. */
bool
SplitThree(const std::string& key, std::string* subject, std::string* field)
{
    const std::size_t first = key.find('.');
    if (first == std::string::npos)
    {
        return false;
    }
    const std::size_t second = key.find('.', first + 1);
    if (second == std::string::npos || second == first + 1 || second + 1 == key.size())
    {
        return false;
    }
    *subject = key.substr(first + 1, second - first - 1);
    *field = key.substr(second + 1);
    return field->find('.') == std::string::npos && !subject->empty();
}

} // namespace

std::string
SubGhzFhssRoleName(SubGhzFhssRole role)
{
    switch (role)
    {
    case SubGhzFhssRole::COORDINATOR:
        return "coordinator";
    case SubGhzFhssRole::RELAY:
        return "relay";
    case SubGhzFhssRole::ENDPOINT:
        return "endpoint";
    }
    return "unknown";
}

bool
SubGhzFhssTopologyDescriptor::TryFromText(const std::string& text,
                                          const std::string& name,
                                          SubGhzFhssTopologyDescriptor* out,
                                          std::string* error)
{
    std::vector<SubGhzFhssKeyedLine> lines;
    if (!SubGhzFhssReadKeyedLines(text, name, &lines, error))
    {
        return false;
    }

    SubGhzFhssTopologyDescriptor d;
    // Insertion order is kept so that a scenario is assembled in the order it was written.
    std::map<std::string, std::size_t> deviceIndex;
    std::map<std::string, std::size_t> networkIndex;
    std::string levelSourceWord;
    bool sawSchemaVersion = false;

    for (const SubGhzFhssKeyedLine& entry : lines)
    {
        if (entry.hasOrigin)
        {
            Fault(error,
                  name,
                  entry.line,
                  "`" + entry.key +
                      "` declares an origin; a descriptor states what to build, not what was "
                      "measured");
            return false;
        }

        const std::string& key = entry.key;
        std::string why;

        if (key == "@schema_version")
        {
            uint32_t version = 0;
            if (!SubGhzFhssParseUint(entry.value, &version, &why))
            {
                Fault(error, name, entry.line, "`@schema_version`: " + why);
                return false;
            }
            if (version != 1)
            {
                std::ostringstream os;
                os << "`@schema_version` is " << version << "; this version of the module reads 1";
                Fault(error, name, entry.line, os.str());
                return false;
            }
            d.schemaVersion = version;
            sawSchemaVersion = true;
            continue;
        }
        if (key == "@descriptor_id")
        {
            d.descriptorId = entry.value;
            continue;
        }
        if (key == "mac")
        {
            d.mac = entry.value;
            continue;
        }
        if (key == "levels.source")
        {
            levelSourceWord = entry.value;
            if (entry.value == "table")
            {
                d.levelSource = SubGhzFhssLevelSourceKind::TABLE;
            }
            else if (entry.value == "propagation")
            {
                d.levelSource = SubGhzFhssLevelSourceKind::PROPAGATION;
            }
            else
            {
                Fault(error,
                      name,
                      entry.line,
                      "`levels.source` must be `table` or `propagation`, found `" + entry.value +
                          "`");
                return false;
            }
            continue;
        }
        if (key == "levels.table")
        {
            d.levelTable = entry.value;
            continue;
        }
        if (key == "levels.model")
        {
            d.propagationModel = entry.value;
            continue;
        }

        std::string subject;
        std::string field;

        if (key.rfind("network.", 0) == 0)
        {
            if (!SplitThree(key, &subject, &field))
            {
                Fault(error, name, entry.line, "`" + key + "` is not `network.<id>.<field>`");
                return false;
            }
            if (!networkIndex.count(subject))
            {
                networkIndex[subject] = d.networks.size();
                SubGhzFhssNetworkSpec spec;
                spec.id = subject;
                d.networks.push_back(spec);
            }
            SubGhzFhssNetworkSpec& spec = d.networks[networkIndex[subject]];
            if (field == "schedule")
            {
                spec.schedule = entry.value;
            }
            else if (field == "coordinator")
            {
                spec.coordinator = entry.value;
            }
            else
            {
                Fault(error, name, entry.line, "unknown network field `" + field + "`");
                return false;
            }
            continue;
        }

        if (key.rfind("device.", 0) == 0)
        {
            if (!SplitThree(key, &subject, &field))
            {
                Fault(error, name, entry.line, "`" + key + "` is not `device.<id>.<field>`");
                return false;
            }
            if (!deviceIndex.count(subject))
            {
                deviceIndex[subject] = d.devices.size();
                SubGhzFhssDeviceSpec spec;
                spec.id = subject;
                d.devices.push_back(spec);
            }
            SubGhzFhssDeviceSpec& spec = d.devices[deviceIndex[subject]];
            if (field == "network")
            {
                spec.network = entry.value;
            }
            else if (field == "class")
            {
                spec.deviceClass = entry.value;
            }
            else if (field == "parent")
            {
                spec.parent = entry.value;
            }
            else if (field == "role")
            {
                if (!RoleFromName(entry.value, &spec.role))
                {
                    Fault(error,
                          name,
                          entry.line,
                          "`" + entry.value + "` is not a role (coordinator, relay, endpoint)");
                    return false;
                }
            }
            else if (field == "position")
            {
                if (!SubGhzFhssParseVector3(entry.value, spec.position, &why))
                {
                    Fault(error, name, entry.line, "`" + key + "`: " + why);
                    return false;
                }
                spec.hasPosition = true;
            }
            else if (field == "velocity")
            {
                if (!SubGhzFhssParseVector3(entry.value, spec.velocity, &why))
                {
                    Fault(error, name, entry.line, "`" + key + "`: " + why);
                    return false;
                }
            }
            else if (field == "mobility")
            {
                if (entry.value == "static")
                {
                    spec.mobility = SubGhzFhssMobilityKind::STATIC;
                }
                else if (entry.value == "constant-velocity")
                {
                    spec.mobility = SubGhzFhssMobilityKind::CONSTANT_VELOCITY;
                }
                else
                {
                    Fault(error,
                          name,
                          entry.line,
                          "`" + entry.value +
                              "` is not a mobility model (static, constant-velocity)");
                    return false;
                }
            }
            else
            {
                Fault(error, name, entry.line, "unknown device field `" + field + "`");
                return false;
            }
            continue;
        }

        Fault(error, name, entry.line, "unknown descriptor key `" + key + "`");
        return false;
    }

    if (!sawSchemaVersion)
    {
        if (error)
        {
            *error = name + ": no `@schema_version`";
        }
        return false;
    }
    if (d.descriptorId.empty())
    {
        if (error)
        {
            *error = name +
                     ": no `@descriptor_id`; a descriptor must name itself so that a result can "
                     "cite the shape it came from";
        }
        return false;
    }
    if (levelSourceWord.empty())
    {
        if (error)
        {
            *error = name + ": no `levels.source`";
        }
        return false;
    }

    *out = d;
    return true;
}

SubGhzFhssTopologyDescriptor
SubGhzFhssTopologyDescriptor::FromFile(const std::string& path)
{
    std::string text;
    std::string error;
    NS_ABORT_MSG_UNLESS(SubGhzFhssReadFile(path, &text, &error), error);
    SubGhzFhssTopologyDescriptor d;
    NS_ABORT_MSG_UNLESS(TryFromText(text, path, &d, &error), error);
    return d;
}

const SubGhzFhssDeviceSpec*
SubGhzFhssTopologyDescriptor::Find(const std::string& id) const
{
    for (const SubGhzFhssDeviceSpec& spec : devices)
    {
        if (spec.id == id)
        {
            return &spec;
        }
    }
    return nullptr;
}

const SubGhzFhssNetworkSpec*
SubGhzFhssTopologyDescriptor::FindNetwork(const std::string& id) const
{
    for (const SubGhzFhssNetworkSpec& spec : networks)
    {
        if (spec.id == id)
        {
            return &spec;
        }
    }
    return nullptr;
}

std::vector<std::string>
SubGhzFhssTopologyDescriptor::ChildrenOf(const std::string& id) const
{
    std::vector<std::string> out;
    for (const SubGhzFhssDeviceSpec& spec : devices)
    {
        if (spec.parent == id)
        {
            out.push_back(spec.id);
        }
    }
    return out;
}

bool
SubGhzFhssValidateTopology(const SubGhzFhssTopologyDescriptor& descriptor,
                           const SubGhzFhssTopologyRequirements& requirements,
                           std::vector<std::string>* problems)
{
    const std::size_t before = problems->size();
    const auto say = [problems](const std::string& what) { problems->push_back(what); };

    if (descriptor.devices.empty())
    {
        say("the descriptor declares no devices");
    }
    if (descriptor.networks.empty())
    {
        say("the descriptor declares no networks");
    }

    // The medium-access profile is one per scenario and must exist.
    if (descriptor.mac.empty())
    {
        say("no `mac` profile is named");
    }
    else if (!requirements.macProfiles.empty() && !requirements.macProfiles.count(descriptor.mac))
    {
        say("`mac` names `" + descriptor.mac + "`, which no medium-access profile defines");
    }

    // Level source: a table needs the table, propagation needs positions.
    if (descriptor.levelSource == SubGhzFhssLevelSourceKind::TABLE)
    {
        if (descriptor.levelTable.empty())
        {
            say("`levels.source` is `table` but no `levels.table` is named");
        }
        if (!descriptor.propagationModel.empty())
        {
            say("`levels.source` is `table` but `levels.model` is also given; a descriptor may "
                "declare one source of levels, not two");
        }
        if (requirements.links == nullptr)
        {
            say("`levels.source` is `table` but no link table was provided to validate against");
        }
    }
    else
    {
        if (descriptor.propagationModel.empty())
        {
            say("`levels.source` is `propagation` but no `levels.model` is named");
        }
        if (!descriptor.levelTable.empty())
        {
            say("`levels.source` is `propagation` but `levels.table` is also given; a descriptor "
                "may declare one source of levels, not two");
        }
    }

    // Networks: exactly one coordinator each, and a schedule that exists.
    for (const SubGhzFhssNetworkSpec& net : descriptor.networks)
    {
        if (net.schedule.empty())
        {
            say("network `" + net.id + "` names no schedule");
        }
        else if (!requirements.schedules.empty() && !requirements.schedules.count(net.schedule))
        {
            say("network `" + net.id + "` names schedule `" + net.schedule +
                "`, which no schedule profile defines");
        }

        if (net.coordinator.empty())
        {
            say("network `" + net.id + "` names no coordinator");
        }
        else
        {
            const SubGhzFhssDeviceSpec* coordinator = descriptor.Find(net.coordinator);
            if (coordinator == nullptr)
            {
                say("network `" + net.id + "` names coordinator `" + net.coordinator +
                    "`, which is not a device of this descriptor");
            }
            else if (coordinator->network != net.id)
            {
                say("network `" + net.id + "` names coordinator `" + net.coordinator +
                    "`, which belongs to network `" + coordinator->network + "`");
            }
            else if (coordinator->role != SubGhzFhssRole::COORDINATOR)
            {
                say("network `" + net.id + "` names coordinator `" + net.coordinator +
                    "`, whose role is `" + SubGhzFhssRoleName(coordinator->role) + "`");
            }
        }

        std::vector<std::string> claiming;
        for (const SubGhzFhssDeviceSpec& device : descriptor.devices)
        {
            if (device.network == net.id && device.role == SubGhzFhssRole::COORDINATOR)
            {
                claiming.push_back(device.id);
            }
        }
        if (claiming.size() > 1)
        {
            std::ostringstream os;
            os << "network `" << net.id << "` has " << claiming.size() << " coordinators (";
            for (std::size_t i = 0; i < claiming.size(); ++i)
            {
                os << (i ? ", " : "") << "`" << claiming[i] << "`";
            }
            os << "); access is coordinated by exactly one";
            say(os.str());
        }
    }

    for (const SubGhzFhssDeviceSpec& device : descriptor.devices)
    {
        const std::string self = "device `" + device.id + "`";

        if (device.network.empty())
        {
            say(self + " belongs to no network");
        }
        else if (descriptor.FindNetwork(device.network) == nullptr)
        {
            say(self + " names network `" + device.network + "`, which is not declared");
        }

        if (device.deviceClass.empty())
        {
            say(self + " names no device class");
        }
        else if (!requirements.radioClasses.empty() &&
                 !requirements.radioClasses.count(device.deviceClass))
        {
            say(self + " is of class `" + device.deviceClass + "`, which no radio profile defines");
        }

        // Parent relation: present unless coordinator, in the same network, and not itself.
        if (device.role == SubGhzFhssRole::COORDINATOR)
        {
            if (!device.parent.empty())
            {
                say(self + " is a coordinator and also declares parent `" + device.parent +
                    "`; a coordinator forwards for others and through none");
            }
        }
        else if (device.parent.empty())
        {
            say(self + " has role `" + SubGhzFhssRoleName(device.role) +
                "` and no parent, so nothing would carry its frames");
        }
        else if (device.parent == device.id)
        {
            say(self + " is its own parent");
        }
        else
        {
            const SubGhzFhssDeviceSpec* parent = descriptor.Find(device.parent);
            if (parent == nullptr)
            {
                say(self + " names parent `" + device.parent +
                    "`, which is not a device of this descriptor");
            }
            else
            {
                if (parent->network != device.network && !device.network.empty())
                {
                    say(self + " has parent `" + device.parent + "` in network `" +
                        parent->network + "`, while it is in `" + device.network +
                        "`; a frame does not cross networks by forwarding");
                }
                if (parent->role == SubGhzFhssRole::ENDPOINT)
                {
                    say(self + " has parent `" + device.parent +
                        "`, whose role is `endpoint`; an endpoint forwards nothing");
                }
            }
        }

        // Levels: propagation needs a position; a table needs an entry for each hop.
        if (descriptor.levelSource == SubGhzFhssLevelSourceKind::PROPAGATION && !device.hasPosition)
        {
            say(self + " has no position, and levels come from a propagation model");
        }
        if (device.mobility == SubGhzFhssMobilityKind::CONSTANT_VELOCITY)
        {
            if (descriptor.levelSource != SubGhzFhssLevelSourceKind::PROPAGATION)
            {
                say(self + " moves, but levels come from a table, which cannot vary with "
                           "position");
            }
            const bool still =
                device.velocity[0] == 0 && device.velocity[1] == 0 && device.velocity[2] == 0;
            if (still)
            {
                say(self + " declares `constant-velocity` mobility and no velocity");
            }
        }
    }

    // A cycle in the parent relation would never terminate when a frame is forwarded.
    for (const SubGhzFhssDeviceSpec& device : descriptor.devices)
    {
        std::set<std::string> seen;
        const SubGhzFhssDeviceSpec* walk = &device;
        while (walk != nullptr && !walk->parent.empty())
        {
            if (!seen.insert(walk->id).second)
            {
                say("the parent relation has a cycle through device `" + device.id + "`");
                break;
            }
            walk = descriptor.Find(walk->parent);
        }
    }

    // Under a tabulated source every hop that will carry frames needs an entry, in both
    // directions: the model acknowledges, so it transmits each way.
    if (descriptor.levelSource == SubGhzFhssLevelSourceKind::TABLE && requirements.links != nullptr)
    {
        for (const SubGhzFhssDeviceSpec& device : descriptor.devices)
        {
            if (device.parent.empty())
            {
                continue;
            }
            if (!requirements.links->Has(device.id, device.parent))
            {
                say("link table `" + requirements.links->Id() + "` has no entry for `" + device.id +
                    "` to `" + device.parent + "`");
            }
            if (!requirements.links->Has(device.parent, device.id))
            {
                say("link table `" + requirements.links->Id() + "` has no entry for `" +
                    device.parent + "` to `" + device.id +
                    "`; an acknowledgement travels the other way");
            }
        }
    }

    return problems->size() == before;
}

} // namespace ns3
