# ns3-subghz-fhss-link

**A spectrum-level ns-3 model of a sub-GHz frequency-hopping link, calibrated against hardware.**

> **Status: scaffold.** The module structure, build files and test harness are in place.
> The model is not yet implemented and nothing here has been compiled. Do not cite this
> revision for results.

## What this is

An [ns-3](https://www.nsnam.org/) contrib module that models frequency-hopping networks
in the 902–928 MHz ISM band — coordinated access, store-and-forward relaying, and the
coexistence of independent networks in the same band. The model is driven entirely by
versioned parameter tables and a topology descriptor: network shape, levels and timing
arrive from configuration, never from the source. Any network the descriptor can express
is a network the model can run; see [`ROADMAP.md`](ROADMAP.md) for how much of that is
built.

It is a **behavioural** model. It aims to reproduce observable link outcomes — frame
success against receive level, retransmission, queueing, airtime, per-hop latency and
throughput — for a radio family whose medium-access mechanism has no public
specification. It does not reconstruct, and does not claim to reconstruct, any vendor's
firmware. The reference device for calibration is the GE MDS Orbit MCR in its NX915
configuration; the model is named and parameterised for the *measured behaviour* of that
link, not for its internals.

## Why it exists

Two gaps motivate the work.

**No mainline ns-3 model covers this link.** The `lr-wpan` module's spectrum helper
builds power spectral density for the 2.4 GHz channels only, so the sub-GHz band is
unreachable at the spectral layer even when the sub-GHz PHY options are selected. Wi-Fi
and LoRaWAN models differ in modulation, timing and medium access. A scenario built on
any of them gets either the band or the access method wrong, and a model that is wrong in
the access layer cannot answer questions about contention.

**The quantities that matter are not observable on the hardware.** Commercial radios of
this class expose frame *outcomes* — retransmissions, transmit-queue discards,
transmission failures — which are consequences of contention for the medium rather than
contention itself. Channel occupancy and medium-access time are not exposed at all. A
wideband software-defined radio capture over a conducted path can measure the hopping
sequence, dwell boundaries and per-channel occupancy directly; this module is where those
measurements become a simulable access layer, so that the mechanistic question can be
asked in simulation and the correspondence between the two environments becomes an object
of declared calibration rather than an assumption.

## Research claims

The module exists to settle three questions, stated as hypotheses with the condition that
would refute each one and the threshold that decides, fixed before the deciding data
exists. They are registered in [`docs/hypotheses.md`](docs/hypotheses.md), which is
append-only:

- **H1** — when networks share the band, does a spectrum-level model predict coexistence
  better than a single-collision-domain one? The cheaper abstraction is pre-committed as
  the reported answer if it turns out to be sufficient.
- **H2** — are the medium-access parameters identifiable from the outcomes a commercial
  radio exposes, or only with a wideband occupancy capture added?
- **H3** — do parameters calibrated on some network shapes predict a shape withheld from
  the calibration, without refitting? Generality of expression follows from making shape an
  input; generality of validity does not, and this is the test of it.

**On terminology.** In the taxonomy this field uses, a *digital model* has no automatic
data flow, a *digital shadow* has automatic flow from the physical system, and a *digital
twin* has it in both directions [Kritzinger2018]. Measurements reach this model as released
artifacts, moved by a person, so it is a digital model and is described as one here.

## Scope

**Modelled**

- Per-dwell channel selection over a configurable hop set, with a declared dwell phase
- Frame timing: medium access, preamble, payload at the modem rate, acknowledgement
- Frames that do not cross a channel change, with a synthesiser guard per dwell
- Frame error from receive level and interference, not from distance alone
- Per-hop automatic repeat request with a configurable attempt limit
- Drop-tail queueing, packet concatenation and stale-packet discard
- Layer-2 store-and-forward relaying with per-level forwarding opportunities
- Coexistence of any number of independent networks in the same band, interference
  following from their schedules and spectra rather than from an assumption
- Arbitrary network shape — any depth of relaying, any fanout — from a validated
  descriptor rather than from a scenario program
- Heterogeneous devices within one scenario: differing modem rate, transmit power, hop set
  and dwell phase
- Receive levels either tabulated from measurement or computed from a propagation model,
  the choice declared in the provenance
- Devices in motion, with levels re-evaluated as positions change

**Not modelled**

- Vendor firmware behaviour of any kind
- Fragmentation (frames above the configured threshold are counted and dropped)
- Duplicate delivery from a lost acknowledgement
- Adaptive data rate

## Parameter provenance and validity

Every parameter in a model table declares where its value came from:

| Origin | Meaning |
|---|---|
| `datasheet` | Manufacturer-published fact |
| `profile` | Configuration read back from the device |
| `nominal` | Starting value, not measured |
| `calibrated` | Fitted to measurements, with the fitting report, partition and error |

Each table also declares a **validity envelope** — the rates, receive-level margins and
packet sizes over which it was established — and a `calibrated` mark of `false`,
`partial` or `true`. A calibration produces a *new* table with a new identifier; existing
tables are never edited, so earlier runs stay reproducible.

A result produced outside a table's declared envelope is not a result of this model.

## Relationship to the laboratory

This repository is an independent **consumer** of the
[CISEI SmartGrid Lab](https://github.com/PUC-PR-CISEI-LAB/cisei-smartgrid-lab) at PUCPR,
not a part of it. Measurements used for calibration and validation are obtained as
released artifacts, or by requesting measurement runs through that platform's published
access path. Artifacts consumed are recorded in [`data/README.md`](data/README.md) with
their source identifiers, so that any figure in the paper can be traced to the release it
came from.

Running the model needs no access to the laboratory: the published image and the shipped
descriptors are sufficient. Reproducing a *calibration* needs the published measurement
artifacts, and nothing beyond them — every claim made here rests on a table published
alongside it. See [`ROADMAP.md`](ROADMAP.md#infrastructure-and-independence) for the rules
that keep that dependency from becoming an entanglement.

## Layout

```
contrib/subghz-fhss/   the ns-3 module: model, helper, tests, examples, documentation
analysis/             analysis and figure generation for the paper
data/                 record of released artifacts consumed (provenance, not bulk data)
docs/                 model specification, architecture and bibliography
paper/                manuscript sources
```

## Building

Nothing but a container runtime is needed. The image carries a pinned upstream ns-3
release with the module built into it:

```sh
docker run --rm ghcr.io/fsd-dantas/ns3-subghz-fhss-link:latest
```

To build that image from this repository rather than pulling it:

```sh
git clone https://github.com/fsd-dantas/ns3-subghz-fhss-link
cd ns3-subghz-fhss-link
make image-test
```

The image is built from [`Dockerfile`](Dockerfile) and from the upstream release it names,
by the same recipe continuous integration runs. It is never captured from a configured
machine, so what is in it can be read off the recipe.

If you already keep an ns-3 tree, the module installs into it instead:

```sh
make build NS3_DIR=/path/to/ns-3    # install, configure and build
make test  NS3_DIR=/path/to/ns-3    # run the module's suite
```

`make help` lists the convenience targets. Requires ns-3.49 or later.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md). The module is written to ns-3 coding conventions
so that parts of it can be offered upstream; please keep that constraint in mind in pull
requests.

## Licence and citation

Code is licensed under GPL-2.0-only, matching ns-3, so that the module can be
redistributed with an ns-3 tree. See [LICENSE](LICENSE).

If you use this module, please cite it using the metadata in
[CITATION.cff](CITATION.cff).

## References

- [ns-3] NS-3 CONSORTIUM. *ns-3 Network Simulator*. Available at: https://www.nsnam.org/.
- [Kritzinger2018] KRITZINGER, W. et al. Digital Twin in manufacturing: a categorical
  literature review and classification. *IFAC-PapersOnLine*, v. 51, n. 11, p. 1016–1022,
  2018.
- [IEEE802154] IEEE. *IEEE Std 802.15.4: Low-Rate Wireless Networks*. New York: IEEE,
  2020.

Further entries are maintained in [`docs/bibliography.bib`](docs/bibliography.bib).
