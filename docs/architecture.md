# Architecture

Target design of the `subghz-fhss` module: how it is put together, and why the parts are
divided where they are. [`model.md`](model.md) states what the model *does*; this document
states what the model *is made of*.

> **Status: target design.** Nothing here is a description of working code. Where this
> document and the source disagree, the source is behind.

## The requirement

The module must serve an arbitrary network, not one shape with parameters. Four
capabilities have to hold at the same time:

1. **Arbitrary single network** — any depth of store-and-forward relaying, any fanout,
   any assignment of roles.
2. **Coexisting networks** — several independent networks in the same band, where whether
   they interfere follows from their schedules and spectra rather than from an assumption.
3. **Heterogeneous devices** — modem rate, transmit power, hop set and dwell phase differ
   between devices within one scenario.
4. **Mobility** — receive levels change during a run.

These four fail in different ways, but they fail for one shared reason: a model that
expresses network shape *in code* can only run the shapes someone wrote a program for.
Hence the first rule of this design:

> **Network shape is an input, validated on load. No class in the model is written against
> a particular shape, and no scenario program encodes one.**

## Decisions

**D1 — Build on the ns-3 spectrum channel, not on a bespoke one.** Devices attach to a
`SpectrumChannel` with propagation loss models. Interference between two transmitters is
then the ordinary consequence of their power spectral densities overlapping in time and
frequency, and requires no code that knows how many networks exist. A bespoke channel
with a single collision domain would have to be rewritten to admit the second network;
this cannot, because it never assumed the first.

**D1a — The medium is reached through an interface, with two implementations.** D1 is a
claim, not a fact: if networks rarely overlap in time and frequency, the cheaper
single-collision-domain abstraction may predict coexistence just as well. That is
[H1](hypotheses.md#h1--abstraction-error), and it is answerable only if both abstractions
live behind one interface, selected by a parameter, with schedules, queueing, repeat
request, level source and seeds held identical. Two programs cannot be compared; one
program in two configurations can. The physical and access layers therefore talk to a
`Medium`, never to the channel directly — written the other way, admitting the comparator
later means rewriting both.

**D2 — Topology is a validated object, not pointer wiring.** A `TopologyDescriptor` is
loaded, checked and then consulted. Building a network by calling `SetParent` and
`AddChild` from a helper makes the topology un-inspectable, un-serialisable and
un-diffable: there is no moment at which it can be rejected as malformed, so a nonsensical
tree runs and produces plausible numbers.

**D3 — Four kinds of parameter table, not one.** Parameters divide by *scope*: what
belongs to a device class, what belongs to a medium-access configuration, what belongs to
a network's channel schedule, and what belongs to a pair of devices. A single flat table
cannot express two different radios in one scenario, which is capability 3.

**D4 — Receive levels come from an interface over device pair, channel and time.**
`LevelSource` answers "loss between A and B, on channel c, at time t". A tabulated backend
may ignore both `c` and `t`; a propagation backend uses positions at `t`; a fading backend
uses both. Mobility and frequency-selective fading therefore become properties of a backend
rather than changes to the model, and a topology that was never measured is as runnable as
one that was. Both arguments are in the signature from the first implementation: they are
free now and pervasive to add once every caller exists.

**D5 — Medium access is its own class.** Queueing, concatenation, repeat request and
discard-by-waiting are mechanisms with their own state and their own tests. Leaving them
inside a `NetDevice` mixes them with the ns-3 device contract and makes each one testable
only through a full simulation.

**D6 — Forwarding is derived, never mutated in.** The forwarding table is computed from
the descriptor once, and is read-only thereafter.

**D7 — One runner program.** A single example takes a descriptor, a set of tables, a
traffic specification, a seed and a run number. Per-shape programs are how a model ends up
serving one shape.

**D8 — Random streams are partitioned.** Each network holds a stream base; each device
derives its streams from it. Adding a network, or a device, must not perturb the draws of
the ones already there, or no two scenarios are comparable.

**D9 — Tables are immutable and self-describing.** Identifier, provenance per parameter,
validity envelope, and a `calibrated` mark. The loader refuses an unknown key rather than
half-applying a table written for another version.

**D10 — A rejection is returned, not raised.** Every loader and validator has a form that
returns the reason it refused, and an entry point that aborts with that reason. A loader
that only aborts cannot have its refusals tested: the first one ends the test process, so
at most one rejection per binary is assertable, and a layer whose whole purpose is to
refuse bad input would ship with its refusals unexercised. Users keep the loud failure; the
suite gets to assert on the message.

**D11 — Output separates what hardware can observe from what only the simulation knows.**
Frame outcomes, retry counts and discards are observable on a device of this class; channel
occupancy, medium-access time and per-dwell state are not.
[H2](hypotheses.md#h2--identifiability) asks whether the observable set alone identifies
the access parameters, which requires a calibration to be run with the latent set
*withheld*. That is only possible if the tier is a property of each quantity in the output
rather than something a reader infers.

## Classes

### Layer 1 — Inputs

Plain types with no ns-3 dependency, so that loading and validation are testable without
a simulation.

| Class | Responsibility |
|---|---|
| `ParameterTable` | Load a table; expose typed lookup; carry identifier, envelope, provenance and `calibrated` mark; abort on unknown or missing keys |
| `RadioProfile` | One device class: modem rates, transmit power, sensitivity, error-curve shape, supported hop sets |
| `MacProfile` | Access timing, queue depth, attempt limit, concatenation limits, stale timeout, fragmentation threshold |
| `ScheduleProfile` | Hop set, dwell, phase, synthesiser guard |
| `LinkTable` | Level or loss per ordered device pair, each entry declaring its provenance |
| `TopologyDescriptor` | Devices, networks, roles, parent relations, device-class references, positions; the whole shape as data |
| `TopologyValidator` | Rejects a descriptor that is not runnable, naming the offending input |
| `LevelSource` | Interface: loss between two devices, on a channel, at a time |
| `TabulatedLevelSource` | `LevelSource` over a `LinkTable` |
| `PropagationLevelSource` | `LevelSource` over ns-3 propagation loss models and positions |

### Layer 2 — Radio

| Class | Responsibility | Today |
|---|---|---|
| `SubGhzFhssSpectrumValueHelper` | Power spectral density for channels across 902–928 MHz | keep |
| `FhssHopSequence` | Channel occupied at a time; dwell boundaries; whether a duration fits | keep as is |
| `SubGhzFhssSpectrumPhy` | Transmit and receive; integrate interference; frame outcome from signal-to-interference-and-noise ratio | keep, extend |
| `SubGhzFhssMac` | Queue, concatenation, repeat request, stale discard, transmission opportunity within the dwell | new |
| `SubGhzFhssNetDevice` | The ns-3 `NetDevice` contract and nothing else | keep, thinned |
| `SubGhzFhssForwarding` | Next hop from the descriptor | new |
| `SubGhzFhssNetwork` | One coordinated network: schedule, membership, random-stream base | new |
| `SubGhzFhssMedium` | Interface the physical layer transmits and receives through (D1a) | new |
| `SubGhzFhssSpectrumMedium` | Shared spectrum channel; interference from overlap | new |
| `SubGhzFhssSingleDomainMedium` | One frame in the air at a time; the comparator of H1 | new |

### Layer 3 — Assembly

| Class | Responsibility |
|---|---|
| `SubGhzFhssHelper` | Build nodes, devices, networks and forwarding from descriptor and tables; refuse to build an invalid combination |
| `subghz-fhss-run` (example) | The runner of D7 |

## Inputs

### Topology descriptor

The descriptor is the whole shape. An example exercising all four capabilities — two
networks sharing the band, a chain and a star, two device classes, one device in motion:

```yaml
schema_version: 1
descriptor_id: example-two-networks
networks:
  - id: net-a
    schedule: schedule-25ch-fast
    coordinator: a-ap
  - id: net-b
    schedule: schedule-25ch-offset
    coordinator: b-ap
devices:
  - { id: a-ap,  network: net-a, role: coordinator, class: radio-high, position: [0, 0, 10] }
  - { id: a-r1,  network: net-a, role: relay, parent: a-ap, class: radio-high, position: [1200, 0, 8] }
  - { id: a-r2,  network: net-a, role: relay, parent: a-r1, class: radio-low,  position: [2400, 0, 8] }
  - { id: a-e1,  network: net-a, role: endpoint, parent: a-r2, class: radio-low, position: [3100, 200, 4] }
  - { id: b-ap,  network: net-b, role: coordinator, class: radio-high, position: [500, 900, 10] }
  - { id: b-e1,  network: net-b, role: endpoint, parent: b-ap, class: radio-low, position: [900, 1400, 4] }
  - { id: b-e2,  network: net-b, role: endpoint, parent: b-ap, class: radio-low,
      mobility: { model: constant-velocity, velocity: [3.0, 0, 0] } }
levels:
  source: propagation
  model: log-distance
  table: null
mac: mac-default
```

`levels.source` selects the backend of D4: `table` names a `LinkTable` and ignores
positions; `propagation` names a loss model and uses them. A descriptor may not supply
both.

**What the module reads.** The form above is an *authoring* form. The module itself reads a
line-oriented text format with dotted keys, parsed with the standard library alone, so that
building it — and offering parts of it upstream — obliges nobody to install a parser. The
same descriptor as the module reads it:

```
@schema_version = 1
@descriptor_id  = example-two-networks
network.net-a.schedule    = schedule-25ch-fast
network.net-a.coordinator = a-ap
device.a-ap.network  = net-a
device.a-ap.role     = coordinator
device.a-ap.class    = radio-high
device.a-ap.position = 0 0 10
device.a-r1.parent   = a-ap
levels.source = propagation
levels.model  = log-distance
mac = mac-default
```

A parameter table uses the same reader, and additionally requires an origin on every
parameter line. Converting the authoring form to this one is a repository tool, not part of
the module.

### Validation

`TopologyValidator` rejects, naming the input: a device in no network; a network with no
coordinator or more than one; a parent in another network; a cycle in the parent relation;
a role inconsistent with having children; a device class that no `RadioProfile` defines; a
schedule no `ScheduleProfile` defines; a pair with no level under a tabulated source; a
device with neither position nor tabulated level; a declared value outside the envelope of
the table it came from.

A descriptor that passes validation is runnable. That is the whole purpose of the object.

## Testing

Each layer is tested where it can be tested cheaply, so that a failure localises:

- **Inputs** — loading, rejection of every malformed descriptor above, round trip.
- **Level sources** — a tabulated source and an equivalent propagation configuration agree
  on a static geometry; a moving device yields the expected level sequence.
- **Radio** — frame outcome against margin on one link reproduces the declared curve; two
  overlapping transmitters give the predicted outcome; no overlap gives none.
- **Medium access** — one test per mechanism, driven directly rather than through a
  scenario; airtime accounting closes against frame durations.
- **Forwarding and relays** — arbitrary depth and fanout deliver; congestion in one branch
  reaches a device sharing the path.
- **Networks** — adding a second network leaves the first network's trace unchanged when
  their spectra do not overlap, and changes it when they do.
- **Determinism** — a golden trace: same seed and run number, identical output.

## Out of scope

Unchanged from [`model.md`](model.md): no claim about the mechanism inside any device, no
fragmentation, no duplicate delivery from a lost acknowledgement, no adaptive data rate.

## References

- [ns-3] NS-3 CONSORTIUM. *ns-3 Network Simulator*. Available at: https://www.nsnam.org/.
- [IEEE802154] IEEE. *IEEE Std 802.15.4: Low-Rate Wireless Networks*. New York: IEEE, 2020.
