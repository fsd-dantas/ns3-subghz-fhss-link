# Research claims

This document is a **pre-registration**. It states what this model is claimed to do, what
would show the claim to be false, and the threshold that decides — fixed before the
deciding data exists.

It exists because the value of a research artifact is not that it runs. It is that a
reader can re-run a claim and find out it was wrong. A claim with no stated refutation
condition cannot be wrong, and so says nothing.

**The register is append-only.** A hypothesis is never edited once its threshold is
instantiated, except to record its outcome and the artifact that settled it. A claim that
turns out to be unanswerable is withdrawn in place, with the reason, rather than removed.

Opened 2026-12-11.

## Status

| Claim | Short form | Status | Settled by |
|---|---|---|---|
| [H1](#h1--abstraction-error) | A spectrum-level model predicts coexistence better than a single-collision-domain one | open | — |
| [H2](#h2--identifiability) | Outcome-only observables do not identify the access parameters; adding an occupancy capture does | open | — |
| [H3](#h3--transfer-of-calibration) | Parameters calibrated on some network shapes predict unseen ones without refitting | open | — |

Status is one of `open`, `supported`, `not supported`, or `withdrawn`.

## How a threshold is fixed

A threshold stated as a round number chosen after seeing the data is not a threshold. A
threshold stated before any data exists risks being either unreachable or trivial, because
nobody yet knows how repeatable the measurement is.

This register therefore separates the two:

1. **The decision rule is declared now**, in full, including the statistic, the comparison
   and the direction.
2. **Its numeric value is instantiated at a declared gate**, from the variability of
   *replicated runs of one condition* — data that contains no test condition and cannot
   favour either outcome. The value and the date are then recorded here and never changed.

The equivalence margin used throughout is

> **δ(metric) = 2 × the pooled standard deviation of that metric across replicated runs of
> a single condition.**

The rationale is that a model cannot be asked to predict a quantity more precisely than
the measurement reproduces it. Where a comparison needs a relative margin instead, it is
stated with the hypothesis.

All three hypotheses compare **distributions, not means**: latency and delivery ratio are
compared by a two-sample distance over replicated runs, with confidence intervals by
bootstrap over runs. Equivalence is tested against a pre-declared margin on that distance,
not by a test of means, and a comparison is reported as inconclusive when the interval
straddles the margin [Schuirmann1987].

## H1 — Abstraction error

**Claim.** When two or more networks share the band, a spectrum-level model of the link
predicts packet delivery ratio and per-hop latency with lower error than a
single-collision-domain model of the same link, where both are calibrated on
single-network data alone.

**Why it is worth asking.** The cheaper abstraction is the common one, and it is not
obviously wrong: if the networks rarely overlap in time and frequency, a single domain may
predict coexistence perfectly well. The architecture of this module assumes otherwise, and
that assumption is a claim, not a given.

**The comparator.** `single-domain`: at most one frame in the air across all networks at
any instant; frame outcome a function of the margin of receive level over sensitivity
alone; no interference term. Everything else is held identical — the same schedules, the
same queueing, repeat request and relaying, the same level source, the same seeds and run
numbers. The two are selected by a parameter, so the comparison is a configuration change
within one binary rather than a comparison of two programs.

**Calibration protocol.** Both models are fitted to the *same* single-network data. Neither
is shown a coexistence condition before being evaluated on one. A model refitted on the
test condition answers a different question.

**Decision rule.** Over held-out coexistence scenarios, paired by scenario:

- *Supported* when the spectrum-level model's absolute delivery-ratio error is lower by
  more than δ(PDR), with the 95 % bootstrap interval of the paired difference excluding
  zero, and its latency distance to measurement is not worse.
- *Not supported* when that interval includes zero or favours the comparator.
- **Pre-committed**: if the comparator lies within δ of the spectrum-level model, the
  simpler abstraction is reported as sufficient for these conditions, and that is the
  result. The finding that the cheaper model suffices is a finding.

**Prerequisites.** The comparator must exist as a selectable medium; coexistence
measurements must exist for at least two simultaneously active networks.

**Status.** open.

## H2 — Identifiability

**Claim.** The medium-access parameters of this link are **not** identified by outcome-only
observables — the quantities a commercial radio of this class exposes — and **are**
identified when a wideband occupancy capture is added.

**Why it is worth asking.** The quantities that matter are consequences of contention, not
contention itself: a radio reports retransmissions and discards, never channel occupancy
or time spent reaching the medium. If outcome-only data turns out to be sufficient, the
capture apparatus is unnecessary and the model is far cheaper to calibrate. If even the
capture is insufficient, that is a finding about the measurement design and must be
reported as one.

**Observation sets.** Same prior, same data window, same target parameters.

- `O1`, outcome-only: transmit successes and failures, retry counts, queue discards,
  discards by waiting time, synchronisation changes.
- `O2`: `O1` plus per-channel occupancy and dwell boundaries, from a wideband capture over
  a conducted path.

**Method.** Calibration treated as inference, not fitting: approximate Bayesian computation
or Bayesian calibration with an explicit discrepancy term, so that what the model fails to
explain is a term in the model rather than a leftover [KennedyOHagan2001; Sunnaker2013;
Gelman2013].

**Decision rule.** For each target parameter, shrinkage

> s = 1 − (width of the 90 % posterior interval ÷ width of the 90 % prior interval)

and a parameter counts as *identified* when s ≥ 0.7.

- *Supported* when more target parameters are identified under `O2` than under `O1`, and at
  least one moves from unidentified to identified.
- *Not supported, case (a)*: the same parameters are identified under `O1` alone — the
  capture adds nothing.
- *Not supported, case (b)*: no parameter is identified under `O2` — the experiment cannot
  identify them at all. This is a statement about the apparatus, not about the model, and
  is reported as such.

**Prerequisites.** A wideband capture over a conducted path. A calibration harness able to
*withhold* an observation tier, which requires the model's output to distinguish what
hardware can observe from what only the simulation knows. Both inference methods need runs
in the thousands, so batch execution is a prerequisite and not a convenience.

**Status.** open.

## H3 — Transfer of calibration

**Claim.** Parameters calibrated on a set of network shapes predict the outcomes of a shape
withheld from the calibration, within δ, without refitting.

**Why it is worth asking.** This is the only direct test of the claim that the model serves
an arbitrary network. Generality of *expression* follows from making shape an input:
anything the descriptor can express, the model can run. Generality of *validity* does not
follow, and cannot be argued from the design. It holds only if the access layer carries no
state specific to a shape — and for a device family whose medium-access mechanism has no
public specification, that is exactly what nobody can assert from a datasheet.

**Procedure.** Leave-one-shape-out. At least three measured configurations differing in
relay depth and in fanout. Calibrate on all but one, predict the held-out configuration
with no refitting, repeat for each. Splits across *shapes*, not across regimes of one
campaign: a same-campaign split shares the radio environment and the hardware, and so
tests interpolation rather than transfer.

**Decision rule.**

- *Supported* when, for every held-out configuration, delivery-ratio and median per-hop
  latency errors lie within δ, **and** the absolute error shows no monotone growth with
  relay depth (Spearman rank correlation between error and depth not significant at 0.05).
- *Not supported* when any held-out configuration exceeds δ, or when error grows with
  depth.

**What a failure would mean.** Error that grows with depth is evidence of shape-specific
state in the access layer — precisely what this module's architecture assumes to be absent.
If H3 fails that way, the architecture's premise is wrong, and the finding is about the
design of the model and not only about its parameters. That is the most informative outcome
available here and it is not a result to be avoided.

**Prerequisites.** Three or more measured configurations. The discipline of not refitting,
which is a procedural commitment rather than a feature.

**Status.** open.

## What these claims are not

- **Not claims about any vendor's firmware.** Nothing here asserts that the model
  reproduces a mechanism inside a device. The claims are about observable link outcomes.
- **Not claims of validity outside a declared envelope.** Every parameter table states the
  rates, margins and packet sizes over which it was established. A result produced outside
  that envelope is not a result of this model, whatever the hypotheses say.
- **Not a digital-twin claim.** In the taxonomy this field uses, a *digital model* has no
  automatic data flow, a *digital shadow* has automatic flow from the physical system, and
  a *digital twin* has it in both directions [Kritzinger2018]. Measurements reach this
  model as released artifacts, moved by a person. It is therefore a digital model, and is
  described as one. Should an automatic inflow be built, the term becomes *shadow*, and
  only a bidirectional loop would make it a twin.

## Order of work

These three claims are not independent of the order in which the model is built. H2 is the
first to become answerable, because it needs one link rather than many, and because an
identifiability failure found early would invalidate calibration work layered on top of it.
H1 follows, since it needs coexistence and a comparator. H3 is last, because it needs
several measured shapes.

The roadmap is sequenced accordingly: one link, calibrated and validated against held-out
conditions, before any layer that generalises over shape.

## References

- [Gelman2013] GELMAN, A. et al. *Bayesian Data Analysis*. 3rd ed. Boca Raton: CRC Press,
  2013.
- [KennedyOHagan2001] KENNEDY, M. C.; O'HAGAN, A. Bayesian calibration of computer models.
  *Journal of the Royal Statistical Society: Series B*, v. 63, n. 3, p. 425–464, 2001.
- [Kritzinger2018] KRITZINGER, W. et al. Digital Twin in manufacturing: a categorical
  literature review and classification. *IFAC-PapersOnLine*, v. 51, n. 11, p. 1016–1022,
  2018.
- [Morris1991] MORRIS, M. D. Factorial sampling plans for preliminary computational
  experiments. *Technometrics*, v. 33, n. 2, p. 161–174, 1991.
- [Saltelli2008] SALTELLI, A. et al. *Global Sensitivity Analysis: The Primer*. Chichester:
  Wiley, 2008.
- [Schuirmann1987] SCHUIRMANN, D. J. A comparison of the two one-sided tests procedure and
  the power approach for assessing the equivalence of average bioavailability. *Journal of
  Pharmacokinetics and Biopharmaceutics*, v. 15, n. 6, p. 657–680, 1987.
- [Sunnaker2013] SUNNÅKER, M. et al. Approximate Bayesian Computation. *PLoS Computational
  Biology*, v. 9, n. 1, e1002803, 2013.

Entries are maintained in [`bibliography.bib`](bibliography.bib).
