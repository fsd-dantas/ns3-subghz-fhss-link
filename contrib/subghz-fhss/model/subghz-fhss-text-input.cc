/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "subghz-fhss-text-input.h"

#include <cerrno>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace ns3
{

namespace
{

/** Appends a message naming the source and line. */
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
SubGhzFhssTrim(const std::string& s)
{
    const char* ws = " \t\r\n";
    const std::size_t first = s.find_first_not_of(ws);
    if (first == std::string::npos)
    {
        return "";
    }
    const std::size_t last = s.find_last_not_of(ws);
    return s.substr(first, last - first + 1);
}

std::vector<std::string>
SubGhzFhssSplitFields(const std::string& s)
{
    std::vector<std::string> out;
    std::string field;
    for (const char c : s)
    {
        if (c == ',' || c == ' ' || c == '\t')
        {
            if (!field.empty())
            {
                out.push_back(field);
                field.clear();
            }
        }
        else
        {
            field.push_back(c);
        }
    }
    if (!field.empty())
    {
        out.push_back(field);
    }
    return out;
}

bool
SubGhzFhssReadFile(const std::string& path, std::string* out, std::string* error)
{
    std::ifstream in(path, std::ios::binary);
    if (!in)
    {
        if (error)
        {
            *error = "cannot read " + path;
        }
        return false;
    }
    std::ostringstream buffer;
    buffer << in.rdbuf();
    *out = buffer.str();
    return true;
}

bool
SubGhzFhssReadKeyedLines(const std::string& text,
                         const std::string& name,
                         std::vector<SubGhzFhssKeyedLine>* out,
                         std::string* error)
{
    out->clear();
    std::istringstream in(text);
    std::string raw;
    std::size_t number = 0;

    while (std::getline(in, raw))
    {
        ++number;

        // A comment runs to the end of the line, whether it opens the line or follows a value.
        const std::size_t hash = raw.find('#');
        if (hash != std::string::npos)
        {
            raw = raw.substr(0, hash);
        }
        const std::string line = SubGhzFhssTrim(raw);
        if (line.empty())
        {
            continue;
        }

        const std::size_t eq = line.find('=');
        if (eq == std::string::npos)
        {
            Fault(error, name, number, "expected `key = value`, found `" + line + "`");
            return false;
        }

        SubGhzFhssKeyedLine entry;
        entry.line = number;
        entry.key = SubGhzFhssTrim(line.substr(0, eq));
        if (entry.key.empty())
        {
            Fault(error, name, number, "empty key");
            return false;
        }

        std::string rest = SubGhzFhssTrim(line.substr(eq + 1));
        const std::size_t colon = rest.find(':');
        if (colon != std::string::npos)
        {
            entry.origin = SubGhzFhssTrim(rest.substr(colon + 1));
            entry.hasOrigin = true;
            rest = SubGhzFhssTrim(rest.substr(0, colon));
            if (entry.origin.empty())
            {
                Fault(error, name, number, "`" + entry.key + "` declares an empty origin");
                return false;
            }
        }
        entry.value = rest;
        if (entry.value.empty())
        {
            Fault(error, name, number, "`" + entry.key + "` has no value");
            return false;
        }
        out->push_back(entry);
    }
    return true;
}

bool
SubGhzFhssParseDouble(const std::string& s, double* out, std::string* error)
{
    const std::string t = SubGhzFhssTrim(s);
    errno = 0;
    char* end = nullptr;
    const double v = std::strtod(t.c_str(), &end);
    if (t.empty() || end != t.c_str() + t.size() || errno == ERANGE)
    {
        if (error)
        {
            *error = "`" + s + "` is not a number";
        }
        return false;
    }
    *out = v;
    return true;
}

bool
SubGhzFhssParseUint(const std::string& s, uint32_t* out, std::string* error)
{
    const std::string t = SubGhzFhssTrim(s);
    if (t.empty() || t[0] == '-')
    {
        if (error)
        {
            *error = "`" + s + "` is not a non-negative whole number";
        }
        return false;
    }
    errno = 0;
    char* end = nullptr;
    const unsigned long v = std::strtoul(t.c_str(), &end, 10);
    if (end != t.c_str() + t.size() || errno == ERANGE || v > 0xffffffffUL)
    {
        if (error)
        {
            *error = "`" + s + "` is not a non-negative whole number";
        }
        return false;
    }
    *out = static_cast<uint32_t>(v);
    return true;
}

bool
SubGhzFhssParseBool(const std::string& s, bool* out, std::string* error)
{
    const std::string t = SubGhzFhssTrim(s);
    if (t == "true" || t == "1")
    {
        *out = true;
        return true;
    }
    if (t == "false" || t == "0")
    {
        *out = false;
        return true;
    }
    if (error)
    {
        *error = "`" + s + "` is not `true` or `false`";
    }
    return false;
}

bool
SubGhzFhssParseTime(const std::string& s, Time* out, std::string* error)
{
    const std::string t = SubGhzFhssTrim(s);
    const std::size_t split = t.find_first_not_of("+-0123456789.eE");
    if (split == std::string::npos || split == 0)
    {
        if (error)
        {
            *error = "`" + s + "` needs a number and a unit, such as `100ms`";
        }
        return false;
    }
    const std::string number = t.substr(0, split);
    const std::string unit = t.substr(split);

    double scaleToNs = 0;
    if (unit == "ns")
    {
        scaleToNs = 1.0;
    }
    else if (unit == "us")
    {
        scaleToNs = 1e3;
    }
    else if (unit == "ms")
    {
        scaleToNs = 1e6;
    }
    else if (unit == "s")
    {
        scaleToNs = 1e9;
    }
    else if (unit == "min")
    {
        scaleToNs = 60e9;
    }
    else
    {
        if (error)
        {
            *error = "`" + unit + "` is not a time unit (ns, us, ms, s, min)";
        }
        return false;
    }

    double magnitude = 0;
    if (!SubGhzFhssParseDouble(number, &magnitude, error))
    {
        return false;
    }
    *out = NanoSeconds(magnitude * scaleToNs);
    return true;
}

bool
SubGhzFhssParseUintList(const std::string& s, std::vector<uint32_t>* out, std::string* error)
{
    out->clear();
    for (const std::string& field : SubGhzFhssSplitFields(s))
    {
        uint32_t v = 0;
        if (!SubGhzFhssParseUint(field, &v, error))
        {
            return false;
        }
        out->push_back(v);
    }
    return true;
}

bool
SubGhzFhssParseTimeList(const std::string& s, std::vector<Time>* out, std::string* error)
{
    out->clear();
    for (const std::string& field : SubGhzFhssSplitFields(s))
    {
        Time v;
        if (!SubGhzFhssParseTime(field, &v, error))
        {
            return false;
        }
        out->push_back(v);
    }
    return true;
}

bool
SubGhzFhssParseVector3(const std::string& s, double out[3], std::string* error)
{
    const std::vector<std::string> fields = SubGhzFhssSplitFields(s);
    if (fields.size() != 3)
    {
        if (error)
        {
            *error = "`" + s + "` needs three coordinates in metres";
        }
        return false;
    }
    for (std::size_t i = 0; i < 3; ++i)
    {
        if (!SubGhzFhssParseDouble(fields[i], &out[i], error))
        {
            return false;
        }
    }
    return true;
}

} // namespace ns3
