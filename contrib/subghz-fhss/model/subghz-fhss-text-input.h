/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Line-oriented reader shared by every input this module takes, and the scalar parsers
 * that go with it.
 *
 * Two things shape this file. The format is deliberately dependency-free: a parameter
 * table is a text file read with the standard library alone, so that the module can be
 * built, and offered upstream, without obliging anyone to install a parser. And every
 * failure is *returned*, never raised: a loader that aborts on bad input cannot have its
 * rejections tested, because the test process dies with the first one. Entry points that
 * abort are built on top of these, not instead of them.
 *
 * Syntax:
 *
 *   # a comment, and trailing comments after whitespace
 *   @header_key = value            a reserved key describing the file itself
 *   parameter_name = value         a value with no declared origin
 *   parameter_name = value : origin   a value whose origin is declared
 *
 * Blank lines are ignored. A key may hold dots, so that structure can be expressed
 * without nesting. Whitespace around the separators is not significant.
 */

#ifndef SUBGHZ_FHSS_TEXT_INPUT_H
#define SUBGHZ_FHSS_TEXT_INPUT_H

#include "ns3/nstime.h"

#include <cstdint>
#include <string>
#include <vector>

namespace ns3
{

/** \ingroup subghz-fhss  One significant line of an input file. */
struct SubGhzFhssKeyedLine
{
    std::string key;       //!< Left of the separator; keeps its `@` if it is a header key
    std::string value;     //!< Between the separator and the origin, trimmed
    std::string origin;    //!< Declared origin, empty when the line declares none
    bool hasOrigin{false}; //!< Whether an origin was declared at all
    std::size_t line{0};   //!< Line number, so that a message can name the place
};

/**
 * Reads significant lines of \p text.
 *
 * \param text the file contents
 * \param name a name for the source, used in messages
 * \param out the lines read, in order
 * \param error set when the return is false; names the line at fault
 * \return true when every line parsed
 */
bool SubGhzFhssReadKeyedLines(const std::string& text,
                              const std::string& name,
                              std::vector<SubGhzFhssKeyedLine>* out,
                              std::string* error);

/** Reads a whole file into \p out. False and an error if it cannot be read. */
bool SubGhzFhssReadFile(const std::string& path, std::string* out, std::string* error);

/** Removes leading and trailing whitespace. */
std::string SubGhzFhssTrim(const std::string& s);

/** Splits on whitespace and commas, dropping empty fields. */
std::vector<std::string> SubGhzFhssSplitFields(const std::string& s);

bool SubGhzFhssParseDouble(const std::string& s, double* out, std::string* error);
bool SubGhzFhssParseUint(const std::string& s, uint32_t* out, std::string* error);
bool SubGhzFhssParseBool(const std::string& s, bool* out, std::string* error);

/**
 * Parses a time with an explicit unit, such as `100ms`.
 *
 * A bare number is refused: a dwell of `100` is a different model depending on whether
 * the author meant seconds or milliseconds, and the file must say which.
 */
bool SubGhzFhssParseTime(const std::string& s, Time* out, std::string* error);

bool SubGhzFhssParseUintList(const std::string& s,
                             std::vector<uint32_t>* out,
                             std::string* error);
bool SubGhzFhssParseTimeList(const std::string& s, std::vector<Time>* out, std::string* error);

/** Parses three coordinates in metres. */
bool SubGhzFhssParseVector3(const std::string& s, double out[3], std::string* error);

} // namespace ns3

#endif /* SUBGHZ_FHSS_TEXT_INPUT_H */
