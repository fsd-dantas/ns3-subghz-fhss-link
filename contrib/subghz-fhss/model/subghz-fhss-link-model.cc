/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * NOT YET IMPLEMENTED.
 *
 * The declarations in subghz-fhss-link-model.h fix the intended interface of SubGhzFhssLinkModel so that the
 * module's structure, build and test harness can be reviewed before the behaviour is
 * written. Every entry point below aborts rather than returning a plausible value: a
 * half-built model that runs is worse than one that refuses to.
 */

#include "subghz-fhss-link-model.h"

#include "ns3/abort.h"
#include "ns3/log.h"

namespace ns3
{

NS_LOG_COMPONENT_DEFINE("SubGhzFhssLinkModel");

// TODO(SubGhzFhssLinkModel): implement. See docs/model.md for the intended behaviour and
// the parameter table that drives it.

} // namespace ns3
