# Roadmap

How the module gets from a scaffold to a model that serves an arbitrary network in the
902–928 MHz band. [`docs/architecture.md`](docs/architecture.md) is the target design;
this document is the order of work and the condition for calling each step done.

## Rules for every phase

- **A phase ends green.** The library links and the test suite passes at the end of each
  phase, never only at the end of several.
- **A phase ends with tests that would fail without it.** An exit criterion is a command
  someone else can run, not a judgement.
- **Nothing enters the source that belongs in a table.** A value hard-coded in C++ is a
  defect even when it is the right value.
- **A table is never edited.** A new value means a new table identifier, so that earlier
  results stay reproducible.
- **Traces stay deterministic.** If a phase changes a trace, the pull request says why.

## Phase 0 — A build anyone can reproduce

**Goal.** One command produces a tree in which the module compiles and its tests run, on a
machine with nothing installed but a container runtime.

**Work.** A container recipe that fetches the pinned ns-3 release, places the module,
configures with tests and examples, builds and runs the suite. A published image built by
the recipe. A continuous-integration job that does the same on a clean runner.

**Exit criterion.** A clean machine goes from clone to a passing test suite with one
command, and the same job runs in continuous integration. The image is built from the
published recipe — never captured from a machine someone configured by hand, because an
image built that way carries whatever else was on that machine and cannot be audited.

## Phase 1 — Inputs and validation

**Goal.** The shape of a network, and every parameter, exist as data that can be rejected.

**Work.** `ParameterTable` with provenance, envelope and `calibrated` mark, aborting on an
unknown key. `RadioProfile`, `MacProfile`, `ScheduleProfile`, `LinkTable`.
`TopologyDescriptor` and `TopologyValidator`. Published schemas for all five. No
simulation behaviour in this phase.

**Exit criterion.** Every rejection case listed in the architecture is covered by a test
that asserts the message names the offending input. A valid descriptor of a two-network,
two-device-class, mobile-device scenario loads and round-trips.

## Phase 2 — Receive levels

**Goal.** A topology that was measured and a topology that was only described are equally
runnable, and the difference is visible in the provenance rather than in the code path.

**Work.** The `LevelSource` interface with its time argument. `TabulatedLevelSource` over a
`LinkTable`. `PropagationLevelSource` over ns-3 propagation loss models and positions.

**Exit criterion.** For one static geometry, a tabulated source and the equivalent
propagation configuration agree within a declared tolerance. A device in motion yields the
expected level sequence. A published result states which backend produced its levels.

## Phase 3 — Spectrum and physical layer

**Goal.** Frame outcomes follow from power, interference and noise.

**Work.** Power spectral density across the band for any channel in a hop set. Transmit
and receive on the ns-3 spectrum channel. Outcome from the signal-to-interference-and-noise
ratio, reducing to the margin over sensitivity when nothing overlaps. Per-network stream
bases.

**Exit criterion.** On a single link, the frame-error curve against margin reproduces the
declared shape within tolerance. Two transmitters whose spectra and schedules overlap
produce the predicted degradation; two whose do not produce none.

## Phase 4 — Medium access

**Goal.** The cost of reaching the medium, and what happens to packets waiting for it.

**Work.** `SubGhzFhssMac`: drop-tail queue, concatenation of queued packets sharing a next
hop, repeat request to an attempt limit, discard by waiting time, the synthesiser guard and
the rule that a frame does not cross a dwell boundary. `SubGhzFhssNetDevice` reduced to the
ns-3 device contract.

**Exit criterion.** One test per mechanism, driven directly rather than through a scenario.
Airtime accounting closes against frame durations. An oversized frame is counted and
dropped rather than silently mishandled.

## Phase 5 — Forwarding and relays

**Goal.** Arbitrary depth and fanout, from the descriptor alone.

**Work.** `SubGhzFhssForwarding` computed from the descriptor. Store-and-forward relaying:
receive a whole frame, wait, contend again.

**Exit criterion.** A chain, a star and a tree of differing depth and fanout each deliver
end to end with no change to the model, only to the descriptor. Congestion introduced in
one branch is observable at a device that shares the path.

## Phase 6 — Coexisting networks

**Goal.** Several independent networks in the band, interfering as a consequence rather
than by assumption.

**Work.** `SubGhzFhssNetwork` owning schedule, membership and stream base. Assembly of any
number of networks on one channel.

**Exit criterion.** One, two and three networks run in the same band. Adding a network
whose spectra never overlap the first leaves the first network's trace **identical**;
overlapping them changes it in the direction the physical layer predicts. Stream
independence is asserted, not assumed.

## Phase 7 — Heterogeneous devices and mobility

**Goal.** Devices in one scenario need not be alike, and need not stay still.

**Work.** Per-device-class profile resolution throughout the device and physical layers.
Mobility through the propagation backend, with levels re-evaluated as positions change.

**Exit criterion.** A scenario mixing two modem rates, two transmit powers and two dwell
phases runs and reports per-device outcomes consistent with each device's own profile. A
moving device's link degrades and recovers deterministically under a fixed seed.

## Phase 8 — The runner, and reproducibility

**Goal.** A stranger runs their own topology without writing C++.

**Work.** One example program taking descriptor, tables, traffic specification, seed and
run number. A documented trace format. Shipped example descriptors covering a star, a
chain, a tree and two coexisting networks.

**Exit criterion.** Each shipped example runs from the published image with one command.
The same seed and run number produce a byte-identical trace; a different run number
produces a different one. The quick-start in the README is executed by continuous
integration, so it cannot rot.

## Phase 9 — Calibration and release

**Goal.** Claims with a stated basis, and tables a reader can obtain.

**Work.** The layered calibration of [`docs/model.md`](docs/model.md) — link budget, error
and association, timing and throughput, residual — each from a measurement that does not
depend on the layers above it. Fitting and validation on different regimes of the same
campaign. A tagged release, a citable record, and the tables that back every published
figure.

**Exit criterion.** Every published claim names the table it rests on, that table is
published with the claim, and its envelope and `calibrated` mark are stated. A claim whose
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

## Order

Phases 0 and 1 come first and in that order: nothing can be verified before the build is
reproducible, and nothing can be built before the inputs have a shape.

After phase 1, three strands are independent and may proceed in parallel:

- **levels** — phase 2
- **radio** — phase 3, then 4
- **structure** — phase 5, then 6

Phase 7 needs all three. Phases 8 and 9 follow in order. A phase may be taken up by
whoever is free; the exit criteria are written so that a strand can be reviewed on its own.
