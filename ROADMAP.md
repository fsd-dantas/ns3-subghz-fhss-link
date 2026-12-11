# Roadmap

How the module gets from a scaffold to a model that serves an arbitrary network in the
902–928 MHz band, and in what order. [`docs/architecture.md`](docs/architecture.md) is the
target design; [`docs/hypotheses.md`](docs/hypotheses.md) states what is being claimed and
what would refute it. This document is the sequence of work and the condition for calling
each step done.

**The order is a vertical slice first.** One link, calibrated against measurement and
validated on held-out conditions, before anything that generalises over network shape. The
alternative — building every layer and calibrating at the end — defers the first result
until the last phase and stacks the generalisation layers on a calibration nobody has
tested. A problem of identifiability found at that point invalidates the work built on top
of it. Here the first calibrated and validated result arrives in **phase 4**, and each
later phase extends a model that already has one.

## Status

| Phase | | Claim | State |
|---|---|---|---|
| 0 | [A build anyone can reproduce](#phase-0--a-build-anyone-can-reproduce) | — | **done** |
| 1 | [Inputs and validation](#phase-1--inputs-and-validation) | — | parameter layer done; descriptor open |
| 2 | [One link, end to end](#phase-2--one-link-end-to-end) | — | open |
| 3 | [Calibration of one link](#phase-3--calibration-of-one-link) | H2 | open |
| 4 | [Held-out validation](#phase-4--held-out-validation) | — | open |
| 5 | [Physical-layer completeness](#phase-5--physical-layer-completeness) | — | open |
| 6 | [Relays and arbitrary shape](#phase-6--relays-and-arbitrary-shape) | — | open |
| 7 | [Coexistence](#phase-7--coexistence) | H1 | open |
| 8 | [Heterogeneous devices and mobility](#phase-8--heterogeneous-devices-and-mobility) | — | open |
| 9 | [Transfer](#phase-9--transfer) | H3 | open |
| 10 | [Release](#phase-10--release) | — | open |

## Rules for every phase

- **A phase ends green.** The library links and the test suite passes at the end of each
  phase, never only at the end of several.
- **A phase ends with tests that would fail without it.** An exit criterion is a command
  someone else can run, not a judgement.
- **Nothing enters the source that belongs in a table.** A value hard-coded in C++ is a
  defect even when it is the right value.
- **A table is never edited.** A new value means a new table identifier, so that earlier
  results stay reproducible.
- **A result names its inputs.** Every output carries the descriptor identifier, every
  table identifier, the seed and the run number. A number whose provenance is not in the
  file it sits in cannot be defended a year later.
- **Run cost is a requirement, not an afterthought.** Sensitivity analysis and calibration
  by inference need runs in the thousands; a model that is only convenient to run once is
  not calibratable. Batch execution, seeds derived from a run index and machine-readable
  output are therefore design constraints from phase 2 onward, not features of phase 10.
- **Traces stay deterministic.** If a phase changes a trace, the pull request says why.

## Phase 0 — A build anyone can reproduce

**Goal.** One command produces a tree in which the module compiles and its tests run, on a
machine with nothing installed but a container runtime.

**Exit criterion.** A clean machine goes from clone to a passing test suite with one
command, and the same job runs in continuous integration. The image is built from the
published recipe — never captured from a machine someone configured by hand, because an
image built that way carries whatever else was on that machine and cannot be audited.

**Done.** `make image-test`; the image is published from the recipe on every merge.

## Phase 1 — Inputs and validation

**Goal.** The shape of a network, and every parameter, exist as data that can be rejected.

**Work.** Parameter tables with an origin required of every parameter, a declared envelope
and a calibration mark; radio, medium-access and schedule profiles; the link table. Then
the topology descriptor and its validator, and published schemas. A regulatory rule belongs
here: a declared regime, carried as a table that cites its own legal instrument, against
which a hop set and dwell are checked. Hopping in this band is regulated, and a result
produced from a configuration that could not lawfully be transmitted is worth knowing about
before it is published, not after.

**Exit criterion.** Every rejection case in the architecture is covered by a test that
asserts the message names the offending input. A valid descriptor of a two-network,
two-device-class, mobile-device scenario loads and round-trips. A configuration outside the
declared regulatory regime is flagged.

**State.** The parameter layer is in place: tables, the three profiles and the link table,
with the refusals tested. The descriptor, its validator and the regulatory rule remain.

## Phase 2 — One link, end to end

**Goal.** The thinnest path that produces a trace: one transmitter, one receiver, one
network, frames on the air, outcomes recorded. No relays, no second network, no mobility.

**Work.** Receive levels behind an interface answering *loss between two devices, on a
given channel, at a given time* — the channel argument is there from the start because
frequency-selective fading arrives in phase 5 and retrofitting it would touch every caller.
Two backends: tabulated, and computed from a propagation model, so that a shape nobody has
measured is runnable and the difference shows in the provenance rather than in the code
path. Power spectral density across the band. A physical layer whose frame outcome follows
from margin over sensitivity. A medium-access layer with the access cost, a queue and the
repeat request. **The medium is reached through an interface**, with the spectrum-level
implementation behind it — phase 7 adds the second implementation, and if the layers above
are written against the channel directly, that phase becomes a rewrite of both. The runner,
and a trace that **distinguishes what hardware can observe from what only the simulation
knows**; phase 3 depends on being able to withhold the latter.

**Exit criterion.** A one-link scenario runs from the published image with one command. The
same seed and run number produce a byte-identical trace; a different run number produces a
different one. The trace labels each quantity as observable or latent. A thousand runs
execute as a batch without a thousand invocations.

## Phase 3 — Calibration of one link

**Goal.** Answer [H2](docs/hypotheses.md#h2--identifiability): are the medium-access
parameters identifiable from what a radio exposes, or only with an occupancy capture added?

**Work.** Calibration treated as inference rather than fitting, with an explicit
discrepancy term, so that what the model fails to explain is a term in the model and not a
leftover. The two observation sets of H2, and the harness that withholds one. Posterior
shrinkage per parameter. **Instantiate δ** from replicated runs of a single condition, and
record it in the register with its date, before any held-out condition is touched.

**Exit criterion.** δ is instantiated and recorded. Posteriors under both observation sets,
with shrinkage per parameter. H2's status is set to supported, or to not supported with the
case stated — including the case where the apparatus identifies nothing, which is a finding
about the measurement and is reported as one.

## Phase 4 — Held-out validation

**Goal.** The first result: a calibrated link, validated on conditions it was not fitted to.

**Work.** Comparison of distributions rather than means — a two-sample distance on latency
and delivery ratio over replicated runs, confidence intervals by bootstrap, equivalence
tested against the δ fixed in phase 3. Held-out conditions from the same apparatus but
outside the fitting set. Sensitivity: screening first, then variance-based indices on the
parameters that survive screening; with the parameter count this model carries, going
straight to variance-based indices costs tens of thousands of runs to tell you that most
parameters do not matter.

**Exit criterion.** A calibrated table with a new identifier, its envelope and its
calibration mark. A validation report stating the distance, the interval and the
equivalence outcome per condition. The parameters that matter, and the nominal values that
turn out to threaten the claims.

## Phase 5 — Physical-layer completeness

**Goal.** Close the gaps that a validated single link exposes, each one measurable against
the same apparatus.

**Work.** Per-channel, time-correlated fading with a declared coherence bandwidth, and the
test of whether a hop-set average hides channel-dependent outliers. A receiver selectivity
or blocking mask, with adjacent-channel and capture behaviour. Clock drift between networks
as a parameter, so that schedule alignment is a random process rather than a constant. An
analytic error curve for the modulation alongside the logistic, with the gap between them
reported rather than hidden. An external interferer driven by a recorded capture, which
gives the model a real stressor without modelling the interferer.

**Exit criterion.** Each mechanism has a test and a parameter with a declared origin. The
fading result states whether per-channel variation changes a conclusion drawn from the
average. The reported gap between the analytic and logistic curves is part of the model's
documentation, not a footnote.

## Phase 6 — Relays and arbitrary shape

**Goal.** Any depth and fanout, from the descriptor alone.

**Work.** Forwarding computed from the descriptor. Store-and-forward relaying: receive a
whole frame, wait, contend again.

**Exit criterion.** A chain, a star and a tree of differing depth and fanout each deliver
end to end with no change to the model, only to the descriptor. Congestion introduced in
one branch is observable at a device that shares the path.

## Phase 7 — Coexistence

**Goal.** Answer [H1](docs/hypotheses.md#h1--abstraction-error): does the spectrum-level
abstraction earn its cost?

**Work.** A network object owning schedule, membership and stream base. Any number of
networks on one medium. **The comparator**: a single-collision-domain implementation behind
the same medium interface, selected by a parameter, with everything else held identical —
schedules, queueing, repeat request, level source, seeds. Both fitted to single-network
data only, then evaluated on coexistence.

**Exit criterion.** One, two and three networks run in the same band. Adding a network
whose spectra never overlap the first leaves the first network's trace **identical**;
overlapping them changes it as the physical layer predicts. H1's status is set — including
the pre-committed outcome that the simpler abstraction was sufficient, if that is what the
data says.

## Phase 8 — Heterogeneous devices and mobility

**Goal.** Devices in one scenario need not be alike, and need not stay still.

**Work.** Per-device-class profile resolution through the device and physical layers.
Mobility through the propagation backend, with levels re-evaluated as positions change.

**Exit criterion.** A scenario mixing two modem rates, two transmit powers and two dwell
phases reports per-device outcomes consistent with each device's own profile. A moving
device's link degrades and recovers deterministically under a fixed seed.

## Phase 9 — Transfer

**Goal.** Answer [H3](docs/hypotheses.md#h3--transfer-of-calibration): does a calibration
transfer to a shape it never saw?

**Work.** Leave-one-shape-out over at least three measured configurations differing in
relay depth and fanout. Calibrate on all but one, predict the held-out one without
refitting, repeat. Splits across shapes, not across regimes of one campaign: a
same-campaign split shares the radio environment and the hardware, and so tests
interpolation rather than transfer.

**Exit criterion.** H3's status is set, with the error per held-out configuration and the
test of whether error grows with relay depth. If it does, the finding is about this
module's architecture — which assumes the access layer carries no shape-specific state —
and is reported as such.

## Phase 10 — Release

**Goal.** Claims a reader can obtain, check and cite.

**Work.** A tagged release, a citable record with a persistent identifier, the dataset, and
the tables behind every published figure.

**Exit criterion.** Every published claim names the table it rests on, that table is
published with the claim, and its envelope and calibration mark are stated. A claim whose
table cannot be published is not published either.

## Infrastructure and independence

The project obtains measurements from a laboratory it is not part of, and may use that
laboratory's compute to build and test. Four rules keep the dependency from becoming an
entanglement:

1. **Running the model requires no access to anyone's infrastructure.** The published
   image and the shipped descriptors are sufficient. Reproducing a *calibration* requires
   the published measurement artifacts, and nothing beyond them.
2. **Every published claim rests on a publishable table.** Access to a table that cannot
   be redistributed may inform the work privately — deciding whether the model is right,
   or where it is wrong — but a result offered to a reader is accompanied by the table it
   came from. A claim a reader cannot check is not a claim this project makes.
3. **The build is reproducible from this repository's own recipe.** Borrowed compute makes
   a build faster, never possible.
4. **No artifact here carries identifiers from someone else's environment.** Hostnames,
   addresses, internal document references and operational detail belong to the operator of
   that environment, not to this model. Measurements enter as levels, timings and
   provenance.

## Order, and what can run in parallel

Phases 0 to 4 are a chain and cannot be reordered: nothing is verifiable before the build
is reproducible, nothing is runnable before the inputs have a shape, nothing is calibratable
before a link runs, and nothing is validated before δ exists.

After phase 4 the sequence opens up:

- **Phase 5** is a set of independent mechanisms — fading, selectivity, drift, interferer,
  error curve — each with its own test and its own parameter. They may be taken up in any
  order and by different people.
- **Phase 6** depends only on the descriptor and the medium interface, so it may proceed
  while phase 5 is in progress.
- **Phase 7** needs phase 6 and coexistence measurements.
- **Phase 8** needs phase 6 and the propagation backend; it does not need phase 7.
- **Phase 9** needs phase 6 and three measured shapes, and is the last claim to become
  answerable.

Exit criteria are written so that a phase, or a single mechanism within phase 5, can be
reviewed on its own.
