# Model

Intended behaviour of the `subghz-fhss` module. This document is the specification the
implementation is written against; where the two disagree, one of them is wrong and the
disagreement is a bug.

## What is being modelled

Frequency-hopping networks in the 902-928 MHz ISM band. A network has one coordinator,
endpoints, and store-and-forward relays that extend reach by receiving a whole frame and
re-transmitting it; it hops across a set of channels, residing on each for a dwell time.
Depth of relaying and fanout are arbitrary, devices within a network need not be alike,
and any number of such networks may occupy the band at once.

The shape of a network is an input — a descriptor, validated on load — not something a
scenario program expresses in code. [`architecture.md`](architecture.md) states how that
input is structured and which class answers for which part of the behaviour below.

The model is behavioural. It reproduces observable link outcomes — frame success against
receive level, retransmission, queueing, airtime, per-hop latency, throughput — and makes
no claim about the mechanism inside the device.

## Layers

### Channel schedule

A hop set traversed in order, one channel per dwell, with a declared phase so that the
schedule can be aligned to a measured one. A frame never crosses a dwell boundary, and
each dwell opens with a synthesiser guard during which nothing starts.

This is the layer a wideband capture measures directly, and the reason it is a separate
class: replacing a nominal schedule with a measured one must not require touching
anything else.

### Physical layer

Transmission places power spectral density on the occupied channel. Reception integrates
received power over the occupied band, and the frame outcome follows from the
signal-to-interference-and-noise ratio.

With no overlapping transmitter, the outcome reduces to a function of the margin of
received power over sensitivity — a logistic whose value at zero margin and whose
transition width are parameters. With an overlapping transmitter, interference enters the
denominator. This is what distinguishes the module from a single-collision-domain
abstraction: whether two networks interfere is a consequence of their schedules and
spectral overlap, not an assumption.

### Medium access and queueing

- **Queue**: drop-tail, per radio, of a configured depth.
- **Concatenation**: a frame may carry several queued packets that share a next hop,
  while the sum of payloads and per-packet subheaders fits the configured maximum. The
  batch re-forms on each transmission opportunity.
- **Automatic repeat request**: per hop and per packet, up to a configured attempt limit.
  A failed attempt is charged to every packet in the frame.
- **Discard by waiting time**: a packet that has waited longer than the configured
  timeout is dropped at the next transmission opportunity, including while retransmitting.
- **Fragmentation**: not modelled. A frame above the threshold is counted and dropped, so
  that an oversized frame is visible rather than silently mishandled.

### Relaying

A relay receives a whole frame, waits, and places it on its own queue, where it contends
for the same air time. The wait is either drawn from an interval or taken as the relay
level's own opportunity within the dwell. This is the mechanism by which congestion in one
branch reaches nodes that share the path.

## Parameters

Parameters live in versioned tables, never in source. Each declares an origin —
`datasheet`, `profile`, `nominal` or `calibrated` — and each table declares the validity
envelope over which it was established and whether it is calibrated at all.

The loader aborts on an unknown key. A table written for a later version of the module
must not be silently half-applied, because the result would be plausible and wrong.

## Calibration

Layered, so that each layer is identifiable from a measurement that does not depend on the
layers above it:

1. **Link budget** — receive level against transmit power and path loss.
2. **Error and association** — frame error against margin, from an attenuation sweep.
3. **Timing and throughput** — access cost, per-frame cost and queueing, from load
   regimes.
4. **Residual** — what the three layers above do not explain.

Calibration and validation use different regimes of the same campaign: a regime used to
fit a parameter cannot also be used to validate it. A calibration produces a new table
with a new identifier; the previous table is never edited.

## Determinism

The same seed and run number must produce the same trace. Random streams are fixed by
construction: the frame-error stream and each radio's forwarding-delay stream are offset
from a per-network base, so that adding a network does not perturb the draws of the
others.

## References

- [ns-3] NS-3 CONSORTIUM. *ns-3 Network Simulator*. Available at: https://www.nsnam.org/.
- [IEEE802154] IEEE. *IEEE Std 802.15.4: Low-Rate Wireless Networks*. New York: IEEE, 2020.
