/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "subghz-fhss-parameter-table.h"

#include "ns3/abort.h"

#include <sstream>

namespace ns3
{

namespace
{

/** The reserved keys a table may declare about itself. */
constexpr const char* HEADER_ID = "@table_id";
constexpr const char* HEADER_KIND = "@table_kind";
constexpr const char* HEADER_CALIBRATED = "@calibrated";
constexpr const char* HEADER_QUANTITY = "@quantity";
constexpr const char* HEADER_ENVELOPE = "@envelope.";

bool
OriginFromName(const std::string& s, SubGhzFhssOrigin* out)
{
    if (s == "datasheet")
    {
        *out = SubGhzFhssOrigin::DATASHEET;
        return true;
    }
    if (s == "profile")
    {
        *out = SubGhzFhssOrigin::PROFILE;
        return true;
    }
    if (s == "nominal")
    {
        *out = SubGhzFhssOrigin::NOMINAL;
        return true;
    }
    if (s == "calibrated")
    {
        *out = SubGhzFhssOrigin::CALIBRATED;
        return true;
    }
    return false;
}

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

} // namespace

std::string
SubGhzFhssOriginName(SubGhzFhssOrigin origin)
{
    switch (origin)
    {
    case SubGhzFhssOrigin::DATASHEET:
        return "datasheet";
    case SubGhzFhssOrigin::PROFILE:
        return "profile";
    case SubGhzFhssOrigin::NOMINAL:
        return "nominal";
    case SubGhzFhssOrigin::CALIBRATED:
        return "calibrated";
    }
    return "unknown";
}

bool
SubGhzFhssParameterTable::TryFromText(const std::string& text,
                                      const std::string& name,
                                      SubGhzFhssParameterTable* out,
                                      std::string* error)
{
    std::vector<SubGhzFhssKeyedLine> lines;
    if (!SubGhzFhssReadKeyedLines(text, name, &lines, error))
    {
        return false;
    }

    SubGhzFhssParameterTable table;

    for (const SubGhzFhssKeyedLine& entry : lines)
    {
        if (entry.key[0] == '@')
        {
            if (entry.hasOrigin)
            {
                Fault(error, name, entry.line, "`" + entry.key + "` must not declare an origin");
                return false;
            }
            if (entry.key == HEADER_ID)
            {
                table.m_id = entry.value;
            }
            else if (entry.key == HEADER_KIND)
            {
                table.m_kind = entry.value;
            }
            else if (entry.key == HEADER_CALIBRATED)
            {
                if (entry.value == "false")
                {
                    table.m_calibration = SubGhzFhssCalibration::NONE;
                }
                else if (entry.value == "partial")
                {
                    table.m_calibration = SubGhzFhssCalibration::PARTIAL;
                }
                else if (entry.value == "true")
                {
                    table.m_calibration = SubGhzFhssCalibration::FULL;
                }
                else
                {
                    Fault(error,
                          name,
                          entry.line,
                          "`@calibrated` must be `false`, `partial` or `true`, found `" +
                              entry.value + "`");
                    return false;
                }
            }
            else if (entry.key == HEADER_QUANTITY)
            {
                table.m_quantity = entry.value;
            }
            else if (entry.key.rfind(HEADER_ENVELOPE, 0) == 0)
            {
                const std::string subject = entry.key.substr(std::string(HEADER_ENVELOPE).size());
                if (subject.empty())
                {
                    Fault(error, name, entry.line, "`@envelope.` names no parameter");
                    return false;
                }
                const std::vector<std::string> bounds = SubGhzFhssSplitFields(entry.value);
                if (bounds.size() != 2)
                {
                    Fault(error,
                          name,
                          entry.line,
                          "`" + entry.key + "` needs a lower and an upper bound");
                    return false;
                }
                double lower = 0;
                double upper = 0;
                std::string why;
                if (!SubGhzFhssParseDouble(bounds[0], &lower, &why) ||
                    !SubGhzFhssParseDouble(bounds[1], &upper, &why))
                {
                    Fault(error, name, entry.line, "`" + entry.key + "`: " + why);
                    return false;
                }
                if (lower > upper)
                {
                    Fault(error, name, entry.line, "`" + entry.key + "` has its bounds reversed");
                    return false;
                }
                table.m_envelope[subject] = {lower, upper};
            }
            else
            {
                Fault(error, name, entry.line, "unknown table key `" + entry.key + "`");
                return false;
            }
            continue;
        }

        if (!entry.hasOrigin)
        {
            Fault(error,
                  name,
                  entry.line,
                  "`" + entry.key + "` declares no origin; write `= " + entry.value +
                      " : nominal` if it is not measured");
            return false;
        }
        SubGhzFhssOrigin origin;
        if (!OriginFromName(entry.origin, &origin))
        {
            Fault(error,
                  name,
                  entry.line,
                  "`" + entry.origin +
                      "` is not an origin (datasheet, profile, nominal, calibrated)");
            return false;
        }
        if (table.m_entries.count(entry.key))
        {
            Fault(error, name, entry.line, "`" + entry.key + "` is given twice");
            return false;
        }
        table.m_entries[entry.key] = Entry{entry.value, origin};
        table.m_names.push_back(entry.key);
    }

    if (table.m_id.empty())
    {
        if (error)
        {
            *error = name + ": no `@table_id`; a table must name itself so that a result can "
                            "cite it";
        }
        return false;
    }
    if (table.m_kind.empty())
    {
        if (error)
        {
            *error = name + ": no `@table_kind`";
        }
        return false;
    }

    *out = table;
    return true;
}

SubGhzFhssParameterTable
SubGhzFhssParameterTable::FromFile(const std::string& path)
{
    std::string text;
    std::string error;
    NS_ABORT_MSG_UNLESS(SubGhzFhssReadFile(path, &text, &error), error);
    SubGhzFhssParameterTable table;
    NS_ABORT_MSG_UNLESS(TryFromText(text, path, &table, &error), error);
    return table;
}

const std::string&
SubGhzFhssParameterTable::Id() const
{
    return m_id;
}

const std::string&
SubGhzFhssParameterTable::Kind() const
{
    return m_kind;
}

SubGhzFhssCalibration
SubGhzFhssParameterTable::Calibration() const
{
    return m_calibration;
}

const std::string&
SubGhzFhssParameterTable::Quantity() const
{
    return m_quantity;
}

const std::vector<std::string>&
SubGhzFhssParameterTable::Names() const
{
    return m_names;
}

bool
SubGhzFhssParameterTable::Has(const std::string& name) const
{
    return m_entries.count(name) != 0;
}

SubGhzFhssOrigin
SubGhzFhssParameterTable::OriginOf(const std::string& name) const
{
    const auto it = m_entries.find(name);
    NS_ABORT_MSG_IF(it == m_entries.end(), "table " << m_id << " holds no `" << name << "`");
    return it->second.origin;
}

const std::string&
SubGhzFhssParameterTable::Raw(const std::string& name) const
{
    const auto it = m_entries.find(name);
    NS_ABORT_MSG_IF(it == m_entries.end(), "table " << m_id << " holds no `" << name << "`");
    return it->second.value;
}

namespace
{

/** Shared prelude of the required readers. */
bool
Lookup(const SubGhzFhssParameterTable& table,
       const std::string& name,
       std::string* raw,
       std::string* error)
{
    if (!table.Has(name))
    {
        if (error)
        {
            *error = "table " + table.Id() + " is missing `" + name + "`";
        }
        return false;
    }
    *raw = table.Raw(name);
    return true;
}

/** Prefixes a parse failure with the table and parameter at fault. */
bool
Blame(const SubGhzFhssParameterTable& table,
      const std::string& name,
      bool ok,
      std::string* error)
{
    if (!ok && error)
    {
        *error = "table " + table.Id() + ", `" + name + "`: " + *error;
    }
    return ok;
}

} // namespace

bool
SubGhzFhssParameterTable::TryDouble(const std::string& name, double* out, std::string* error) const
{
    std::string raw;
    if (!Lookup(*this, name, &raw, error))
    {
        return false;
    }
    return Blame(*this, name, SubGhzFhssParseDouble(raw, out, error), error);
}

bool
SubGhzFhssParameterTable::TryUint(const std::string& name, uint32_t* out, std::string* error) const
{
    std::string raw;
    if (!Lookup(*this, name, &raw, error))
    {
        return false;
    }
    return Blame(*this, name, SubGhzFhssParseUint(raw, out, error), error);
}

bool
SubGhzFhssParameterTable::TryBool(const std::string& name, bool* out, std::string* error) const
{
    std::string raw;
    if (!Lookup(*this, name, &raw, error))
    {
        return false;
    }
    return Blame(*this, name, SubGhzFhssParseBool(raw, out, error), error);
}

bool
SubGhzFhssParameterTable::TryTime(const std::string& name, Time* out, std::string* error) const
{
    std::string raw;
    if (!Lookup(*this, name, &raw, error))
    {
        return false;
    }
    return Blame(*this, name, SubGhzFhssParseTime(raw, out, error), error);
}

bool
SubGhzFhssParameterTable::TryUintList(const std::string& name,
                                      std::vector<uint32_t>* out,
                                      std::string* error) const
{
    std::string raw;
    if (!Lookup(*this, name, &raw, error))
    {
        return false;
    }
    return Blame(*this, name, SubGhzFhssParseUintList(raw, out, error), error);
}

bool
SubGhzFhssParameterTable::TryTimeList(const std::string& name,
                                      std::vector<Time>* out,
                                      std::string* error) const
{
    std::string raw;
    if (!Lookup(*this, name, &raw, error))
    {
        return false;
    }
    return Blame(*this, name, SubGhzFhssParseTimeList(raw, out, error), error);
}

bool
SubGhzFhssParameterTable::TryDoubleOr(const std::string& name,
                                      double fallback,
                                      double* out,
                                      std::string* error) const
{
    if (!Has(name))
    {
        *out = fallback;
        return true;
    }
    return TryDouble(name, out, error);
}

bool
SubGhzFhssParameterTable::TryUintOr(const std::string& name,
                                    uint32_t fallback,
                                    uint32_t* out,
                                    std::string* error) const
{
    if (!Has(name))
    {
        *out = fallback;
        return true;
    }
    return TryUint(name, out, error);
}

bool
SubGhzFhssParameterTable::TryBoolOr(const std::string& name,
                                    bool fallback,
                                    bool* out,
                                    std::string* error) const
{
    if (!Has(name))
    {
        *out = fallback;
        return true;
    }
    return TryBool(name, out, error);
}

bool
SubGhzFhssParameterTable::TryTimeOr(const std::string& name,
                                    Time fallback,
                                    Time* out,
                                    std::string* error) const
{
    if (!Has(name))
    {
        *out = fallback;
        return true;
    }
    return TryTime(name, out, error);
}

bool
SubGhzFhssParameterTable::HasEnvelope(const std::string& name) const
{
    return m_envelope.count(name) != 0;
}

std::pair<double, double>
SubGhzFhssParameterTable::Envelope(const std::string& name) const
{
    const auto it = m_envelope.find(name);
    NS_ABORT_MSG_IF(it == m_envelope.end(),
                    "table " << m_id << " declares no envelope for `" << name << "`");
    return it->second;
}

bool
SubGhzFhssParameterTable::InEnvelope(const std::string& name, double value) const
{
    const auto it = m_envelope.find(name);
    if (it == m_envelope.end())
    {
        return true;
    }
    return value >= it->second.first && value <= it->second.second;
}

bool
SubGhzFhssParameterTable::TryRequireKind(const std::string& kind, std::string* error) const
{
    if (m_kind == kind)
    {
        return true;
    }
    if (error)
    {
        *error = "table " + m_id + " is of kind `" + m_kind + "`, not `" + kind + "`";
    }
    return false;
}

bool
SubGhzFhssParameterTable::TryRequireKnownNames(const std::set<std::string>& known,
                                               std::string* error) const
{
    for (const std::string& name : m_names)
    {
        if (!known.count(name))
        {
            if (error)
            {
                *error = "table " + m_id + " sets `" + name +
                         "`, which this version of the module does not implement";
            }
            return false;
        }
    }
    return true;
}

} // namespace ns3
