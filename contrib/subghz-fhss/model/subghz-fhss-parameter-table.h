/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * A parameter table: the only place a value in this module may come from.
 *
 * A table names itself, declares what kind of table it is, states the envelope over which
 * it was established, says whether it is calibrated, and gives an origin for every
 * parameter in it. The origin is required by the syntax rather than by convention: a line
 * without one is refused, because a value whose provenance nobody recorded cannot be
 * defended later.
 *
 *   @table_id   = radio-nominal-0
 *   @table_kind = radio
 *   @calibrated = false
 *   @envelope.modem_rate_bps = 1000000 1250000
 *
 *   modem_rate_bps     = 1250000 : datasheet
 *   rx_sensitivity_dbm = -95     : datasheet
 *   tx_power_dbm       = 30      : profile
 *   phy_overhead       = 1.2ms   : nominal
 *
 * Reading a value that the table does not hold is a programming error and aborts. Reading
 * a table that is malformed is a user error and is *returned*, so that the rejection can
 * be asserted in a test.
 */

#ifndef SUBGHZ_FHSS_PARAMETER_TABLE_H
#define SUBGHZ_FHSS_PARAMETER_TABLE_H

#include "subghz-fhss-text-input.h"

#include "ns3/nstime.h"

#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace ns3
{

/** \ingroup subghz-fhss  Where a parameter's value came from. */
enum class SubGhzFhssOrigin
{
    DATASHEET,  //!< Published by the manufacturer
    PROFILE,    //!< Read back from the device as configured
    NOMINAL,    //!< A starting value, not measured
    CALIBRATED, //!< Fitted to measurements, with a fitting report
};

/** \ingroup subghz-fhss  How far a table has been fitted to measurements. */
enum class SubGhzFhssCalibration
{
    NONE,    //!< `false`
    PARTIAL, //!< `partial`
    FULL,    //!< `true`
};

/** Name of an origin, as it is written in a table. */
std::string SubGhzFhssOriginName(SubGhzFhssOrigin origin);

/**
 * \ingroup subghz-fhss
 *
 * An immutable table of parameters with their origins.
 */
class SubGhzFhssParameterTable
{
  public:
    /**
     * Parses \p text.
     *
     * \param text the table
     * \param name a name for the source, used in messages
     * \param out the table, when the return is true
     * \param error what was wrong, naming the key or line at fault
     * \return true when the table is well formed
     */
    static bool TryFromText(const std::string& text,
                            const std::string& name,
                            SubGhzFhssParameterTable* out,
                            std::string* error);

    /** Loads a table from a file, aborting with the reason if it cannot be used. */
    static SubGhzFhssParameterTable FromFile(const std::string& path);

    const std::string& Id() const;
    const std::string& Kind() const;
    SubGhzFhssCalibration Calibration() const;

    /** What the values measure, when the table declares it; empty otherwise. */
    const std::string& Quantity() const;

    /** Parameter names present, in the order the file gave them. */
    const std::vector<std::string>& Names() const;

    bool Has(const std::string& name) const;

    /** Origin of \p name. Aborts when the table does not hold it. */
    SubGhzFhssOrigin OriginOf(const std::string& name) const;

    /** Unparsed value of \p name. Aborts when the table does not hold it. */
    const std::string& Raw(const std::string& name) const;

    // Required readers: false and an error when the parameter is absent or unparseable.
    bool TryDouble(const std::string& name, double* out, std::string* error) const;
    bool TryUint(const std::string& name, uint32_t* out, std::string* error) const;
    bool TryBool(const std::string& name, bool* out, std::string* error) const;
    bool TryTime(const std::string& name, Time* out, std::string* error) const;
    bool TryUintList(const std::string& name, std::vector<uint32_t>* out, std::string* error) const;
    bool TryTimeList(const std::string& name, std::vector<Time>* out, std::string* error) const;

    // Optional readers: the fallback when absent, an error only when present and unparseable.
    bool TryDoubleOr(const std::string& name,
                     double fallback,
                     double* out,
                     std::string* error) const;
    bool TryUintOr(const std::string& name,
                   uint32_t fallback,
                   uint32_t* out,
                   std::string* error) const;
    bool TryBoolOr(const std::string& name, bool fallback, bool* out, std::string* error) const;
    bool TryTimeOr(const std::string& name, Time fallback, Time* out, std::string* error) const;

    /** True when the table declares an envelope for \p name. */
    bool HasEnvelope(const std::string& name) const;

    /** Closed interval declared for \p name. Aborts when none is declared. */
    std::pair<double, double> Envelope(const std::string& name) const;

    /** True when \p value lies in the declared envelope, or none is declared. */
    bool InEnvelope(const std::string& name, double value) const;

    /** False and an error when the table is not of \p kind. */
    bool TryRequireKind(const std::string& kind, std::string* error) const;

    /**
     * False and an error naming the first parameter that \p known does not contain.
     *
     * This is the rule that keeps a table written for a later version of the module from
     * being silently half-applied: an unrecognised parameter is refused rather than
     * ignored, because ignoring it yields a result that is plausible and wrong.
     */
    bool TryRequireKnownNames(const std::set<std::string>& known, std::string* error) const;

  private:
    struct Entry
    {
        std::string value;
        SubGhzFhssOrigin origin;
    };

    std::string m_id;
    std::string m_kind;
    std::string m_quantity;
    SubGhzFhssCalibration m_calibration{SubGhzFhssCalibration::NONE};
    std::vector<std::string> m_names;
    std::map<std::string, Entry> m_entries;
    std::map<std::string, std::pair<double, double>> m_envelope;
};

} // namespace ns3

#endif /* SUBGHZ_FHSS_PARAMETER_TABLE_H */
