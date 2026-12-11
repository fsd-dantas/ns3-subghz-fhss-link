/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Levels between pairs of devices, each entry declaring where it came from.
 *
 * The table is a parameter table of kind `links`, so an entry is subject to the same rule
 * as any other parameter: it states its origin. A measured entry and an assumed one are
 * therefore distinguishable in the file, which matters because a result computed from a
 * table of assumptions is not a measurement of anything.
 *
 *   @table_id   = links-example-0
 *   @table_kind = links
 *   @quantity   = rx_level_dbm
 *   @calibrated = true
 *
 *   link.a-ap.a-r1 = -65 : calibrated
 *   link.a-r1.a-ap = -66 : calibrated
 *
 * Entries are directed: the level from A at B is not assumed to equal the level from B at
 * A. A model that wants reciprocity must say so; it is not granted by the format.
 */

#ifndef SUBGHZ_FHSS_LINK_TABLE_H
#define SUBGHZ_FHSS_LINK_TABLE_H

#include "subghz-fhss-parameter-table.h"

#include <map>
#include <set>
#include <string>
#include <utility>

namespace ns3
{

/** \ingroup subghz-fhss  What the entries of a link table measure. */
enum class SubGhzFhssLinkQuantity
{
    RX_LEVEL_DBM, //!< Level observed at the receiver, in dBm
    LOSS_DB,      //!< Loss between the two devices, in dB
};

/**
 * \ingroup subghz-fhss
 *
 * Directed per-pair levels, read from a parameter table of kind `links`.
 */
class SubGhzFhssLinkTable
{
  public:
    static bool TryFromTable(const SubGhzFhssParameterTable& table,
                             SubGhzFhssLinkTable* out,
                             std::string* error);
    static SubGhzFhssLinkTable FromTable(const SubGhzFhssParameterTable& table);

    const std::string& Id() const;
    SubGhzFhssLinkQuantity Quantity() const;

    bool Has(const std::string& from, const std::string& to) const;

    /** Value for the ordered pair. Aborts when the table holds none. */
    double Value(const std::string& from, const std::string& to) const;

    /** Origin of the ordered pair's entry. Aborts when the table holds none. */
    SubGhzFhssOrigin OriginOf(const std::string& from, const std::string& to) const;

    /** Every device named by any entry. */
    const std::set<std::string>& Devices() const;

    std::size_t Size() const;

  private:
    std::string m_id;
    SubGhzFhssLinkQuantity m_quantity{SubGhzFhssLinkQuantity::RX_LEVEL_DBM};
    std::map<std::pair<std::string, std::string>, double> m_values;
    std::map<std::pair<std::string, std::string>, SubGhzFhssOrigin> m_origins;
    std::set<std::string> m_devices;
};

} // namespace ns3

#endif /* SUBGHZ_FHSS_LINK_TABLE_H */
