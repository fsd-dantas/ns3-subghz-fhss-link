/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Smallest useful scenario: an access point, one relay and two remotes, with a parameter
 * table given on the command line.
 *
 * NOT YET RUNNABLE — the model is a skeleton. The example is kept in the tree from the
 * start so that the module's public interface is exercised by a consumer as it is
 * written, rather than being discovered to be awkward afterwards.
 */

#include "ns3/core-module.h"

using namespace ns3;

int
main(int argc, char* argv[])
{
    std::string table;

    CommandLine cmd(__FILE__);
    cmd.AddValue("table", "Path to the link-model parameter table", table);
    cmd.Parse(argc, argv);

    NS_ABORT_MSG("fhss-tree-example: the subghz-fhss model is not implemented yet");
    return 0;
}
