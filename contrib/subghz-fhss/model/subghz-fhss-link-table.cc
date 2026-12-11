/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "subghz-fhss-link-table.h"

#include "ns3/abort.h"

namespace ns3
{

bool
SubGhzFhssLinkTable::TryFromTable(const SubGhzFhssParameterTable& table,
                                  SubGhzFhssLinkTable* out,
                                  std::string* error)
{
    if (!table.TryRequireKind("links", error))
    {
        return false;
    }

    SubGhzFhssLinkTable t;
    t.m_id = table.Id();

    const std::string& quantity = table.Quantity();
    if (quantity == "rx_level_dbm")
    {
        t.m_quantity = SubGhzFhssLinkQuantity::RX_LEVEL_DBM;
    }
    else if (quantity == "loss_db")
    {
        t.m_quantity = SubGhzFhssLinkQuantity::LOSS_DB;
    }
    else
    {
        if (error)
        {
            *error = "table " + t.m_id + ": `@quantity` must be `rx_level_dbm` or `loss_db`" +
                     (quantity.empty() ? ", and none is declared" : ", found `" + quantity + "`");
        }
        return false;
    }

    for (const std::string& name : table.Names())
    {
        // An entry is `link.<from>.<to>`; a device identifier may not hold a dot, so the
        // three parts are unambiguous.
        if (name.rfind("link.", 0) != 0)
        {
            if (error)
            {
                *error = "table " + t.m_id + " sets `" + name +
                         "`, which is not an entry of the form `link.<from>.<to>`";
            }
            return false;
        }
        const std::string pair = name.substr(5);
        const std::size_t dot = pair.find('.');
        if (dot == std::string::npos || dot == 0 || dot + 1 == pair.size())
        {
            if (error)
            {
                *error = "table " + t.m_id + ": `" + name + "` does not name two devices";
            }
            return false;
        }
        const std::string from = pair.substr(0, dot);
        const std::string to = pair.substr(dot + 1);
        if (to.find('.') != std::string::npos)
        {
            if (error)
            {
                *error = "table " + t.m_id + ": `" + name +
                         "` holds more than two device names; a device identifier may not "
                         "contain a dot";
            }
            return false;
        }
        if (from == to)
        {
            if (error)
            {
                *error = "table " + t.m_id + ": `" + name + "` is a device paired with itself";
            }
            return false;
        }

        double value = 0;
        if (!table.TryDouble(name, &value, error))
        {
            return false;
        }
        t.m_values[{from, to}] = value;
        t.m_origins[{from, to}] = table.OriginOf(name);
        t.m_devices.insert(from);
        t.m_devices.insert(to);
    }

    if (t.m_values.empty())
    {
        if (error)
        {
            *error = "table " + t.m_id + " holds no link entries";
        }
        return false;
    }

    *out = t;
    return true;
}

SubGhzFhssLinkTable
SubGhzFhssLinkTable::FromTable(const SubGhzFhssParameterTable& table)
{
    SubGhzFhssLinkTable t;
    std::string error;
    NS_ABORT_MSG_UNLESS(TryFromTable(table, &t, &error), error);
    return t;
}

const std::string&
SubGhzFhssLinkTable::Id() const
{
    return m_id;
}

SubGhzFhssLinkQuantity
SubGhzFhssLinkTable::Quantity() const
{
    return m_quantity;
}

bool
SubGhzFhssLinkTable::Has(const std::string& from, const std::string& to) const
{
    return m_values.count({from, to}) != 0;
}

double
SubGhzFhssLinkTable::Value(const std::string& from, const std::string& to) const
{
    const auto it = m_values.find({from, to});
    NS_ABORT_MSG_IF(it == m_values.end(),
                    "link table " << m_id << " holds no entry for " << from << " to " << to);
    return it->second;
}

SubGhzFhssOrigin
SubGhzFhssLinkTable::OriginOf(const std::string& from, const std::string& to) const
{
    const auto it = m_origins.find({from, to});
    NS_ABORT_MSG_IF(it == m_origins.end(),
                    "link table " << m_id << " holds no entry for " << from << " to " << to);
    return it->second;
}

const std::set<std::string>&
SubGhzFhssLinkTable::Devices() const
{
    return m_devices;
}

std::size_t
SubGhzFhssLinkTable::Size() const
{
    return m_values.size();
}

} // namespace ns3
