/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * The cheaper abstraction, kept so that it can be shown to be wrong.
 *
 * One collision domain: a transmission anywhere in the scenario interferes with every
 * reception it overlaps in time, at its full received power, whatever channel either was
 * on. Frequency does not enter into it.
 *
 * This is not a straw man. It is what a model without a spectral layer necessarily
 * assumes, it costs a fraction of the arithmetic, and where networks seldom overlap in
 * time it may predict coexistence as well as the shared-spectrum medium does. Whether the
 * difference between the two matters is
 * [H1](../../../docs/hypotheses.md#h1--abstraction-error); a pre-registered claim needs
 * both arms to exist before the result is known, and this is one of them.
 */

#ifndef SUBGHZ_FHSS_SINGLE_DOMAIN_MEDIUM_H
#define SUBGHZ_FHSS_SINGLE_DOMAIN_MEDIUM_H

#include "subghz-fhss-medium.h"

namespace ns3
{

/**
 * \ingroup subghz-fhss
 *
 * A medium with one collision domain: the comparator of H1.
 */
class SubGhzFhssSingleDomainMedium : public SubGhzFhssMedium
{
  public:
    static TypeId GetTypeId();

    std::string Describe() const override;

  protected:
    /**
     * Always 1: all of an interferer's power counts, on any channel.
     *
     * The arguments are named and unused on purpose. This is the one function in which the
     * two abstractions differ, and the difference is visible in a single line.
     */
    double OverlapFraction(uint32_t victimChannel, uint32_t interfererChannel) const override;
};

} // namespace ns3

#endif /* SUBGHZ_FHSS_SINGLE_DOMAIN_MEDIUM_H */
