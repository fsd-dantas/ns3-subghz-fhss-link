# ns3-subghz-fhss-link

**A spectrum-level ns-3 model of a sub-GHz frequency-hopping link, calibrated against hardware.**

> **Status: scaffold.** The module structure, build files and test harness are in place.
> The model is not yet implemented and nothing here has been compiled. Do not cite this
> revision for results.

## What this is

An [ns-3](https://www.nsnam.org/) contrib module that models a point-to-multipoint,
frequency-hopping link in the 902–928 MHz ISM band, including store-and-forward relays.
The model is driven entirely by versioned parameter tables: topology, levels and timing
arrive from configuration, never from the source.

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

## Scope

**Modelled**

- Per-dwell channel selection over a configurable hop set, with a declared dwell phase
- Frame timing: medium access, preamble, payload at the modem rate, acknowledgement
- Frames that do not cross a channel change, with a synthesiser guard per dwell
- Frame error from receive level and interference, not from distance alone
- Per-hop automatic repeat request with a configurable attempt limit
- Drop-tail queueing, packet concatenation and stale-packet discard
- Layer-2 store-and-forward relaying with per-level forwarding opportunities
- Coexistence of more than one network in the same band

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

Running the model needs no access to the laboratory. Reproducing the *calibration* needs
the released measurement artifacts, and nothing more.

## Layout

```
contrib/subghz-fhss/   the ns-3 module: model, helper, tests, examples, documentation
analysis/             analysis and figure generation for the paper
data/                 record of released artifacts consumed (provenance, not bulk data)
docs/                 model documentation and bibliography
paper/                manuscript sources
```

## Building

The module is built as part of an ns-3 source tree:

```sh
git clone <this repository> ns3-subghz-fhss-link
cp -r ns3-subghz-fhss-link/contrib/subghz-fhss "$NS3_DIR/contrib/"
cd "$NS3_DIR" && ./ns3 configure --enable-tests --enable-examples && ./ns3 build
./test.py -s subghz-fhss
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
