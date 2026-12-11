/*
 * SPDX-License-Identifier: GPL-2.0-only
 */

#include "subghz-fhss-single-domain-medium.h"

namespace ns3
{

NS_OBJECT_ENSURE_REGISTERED(SubGhzFhssSingleDomainMedium);

TypeId
SubGhzFhssSingleDomainMedium::GetTypeId()
{
    static TypeId tid = TypeId("ns3::SubGhzFhssSingleDomainMedium")
                            .SetParent<SubGhzFhssMedium>()
                            .SetGroupName("SubGhzFhss")
                            .AddConstructor<SubGhzFhssSingleDomainMedium>();
    return tid;
}

double
SubGhzFhssSingleDomainMedium::OverlapFraction(uint32_t victimChannel,
                                              uint32_t interfererChannel) const
{
    (void)victimChannel;
    (void)interfererChannel;
    return 1.0;
}

std::string
SubGhzFhssSingleDomainMedium::Describe() const
{
    return "single collision domain: any overlap in time interferes at full power, "
           "whatever the channels; frequency is not modelled";
}

} // namespace ns3
