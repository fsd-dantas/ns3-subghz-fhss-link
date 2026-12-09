# Released artifacts consumed

This directory records **what this project consumed and where it came from**. It is a
provenance record, not a data store: bulk measurement data stays in the release it was
published in, and is cited here by identifier so that any figure in the paper can be
traced back to it.

No artifact obtained under a restriction on redistribution is committed here.

## Record format

One entry per artifact, appended, never edited:

| Field | Meaning |
|---|---|
| `artifact` | Name of the released artifact |
| `source` | The release or dataset it was published in, with its version |
| `identifier` | DOI, dataset identifier or release tag |
| `obtained` | Date obtained |
| `sha256` | Checksum of the file as obtained |
| `used_for` | Which model table, figure or validation step it feeds |
| `licence` | Terms it was released under |

## Entries

### 1. SCADA service dimensioning in a 900 MHz FHSS relay backhaul — characterization data

| Field | Value |
|---|---|
| `artifact` | SCADA service dimensioning in a 900 MHz FHSS relay backhaul — characterization data |
| `source` | `cisei-ssm-t4-characterization`, version 0.2.0, generated 2026-11-30T17:47:56Z |
| `identifier` | Dataset identifier `cisei-ssm-t4-characterization` at version `0.2.0`. **No persistent identifier yet** — the dataset card states that one is assigned at release, and none had been minted when this entry was written. Cite the version, not a DOI, until that changes. |
| `obtained` | 2026-12-09 |
| `sha256` | `438052f3c57e542f6073350141fab5ce77708dcc0613a26933f9b1eccc14bd41` (`manifest.json`). The manifest carries the SHA-256 of all seven files, so this one checksum anchors the whole release; per-file hashes are not duplicated here. |
| `used_for` | Validation of the timing and throughput layer of the model, and the receive levels that drive the error model. Not calibration — see below. |
| `licence` | CC BY 4.0 |

**What it contains.** Telemetry from a bench of six 902-928 MHz frequency-hopping radios
arranged as a tree of store-and-forward relays — one access point, two relays, and remotes
at one, two and three hops. Radio telemetry arrives from two collection planes, one
out-of-band over a wired management path and one in-band over the radio links. Offered
traffic and conditions per window are described separately from the telemetry, and
application-level results of echo traffic are present for the earlier windows. Radios are
designated N1 to N6; addresses, equipment identifiers and firmware are not included.
Missing samples are absent rows, never interpolated.

**How this project uses it.** Three things, all of them validation rather than fitting:

1. Per-hop latency and throughput against offered load, to check that the model's frame
   timing and queueing reproduce the measured relationship at one, two and three hops.
2. Receive level per hop, as the input the error model is evaluated against.
3. The idle windows as a reference for what the bench does with no generated traffic,
   which is the floor any simulated result has to respect.

**What it cannot support.** The dataset carries frame *outcomes*, not the medium itself.
Channel occupancy, medium-access time and the hopping sequence are not in it and are not
derivable from it — that is the asymmetry this project exists to address, and it is why
the hop sequence is a separate measurement rather than something to be recovered from
telemetry. Nor does this release contain the link-model parameter table; see the request
below.

**Publisher's own exclusions, respected here.** One window records a natural erosion of
margin on a relay hop and is marked by the publisher as excluded from the reference; this
project treats it the same way and does not use it for validation. One traffic interval is
withheld from the release as being outside the publishing study's scope. Both are
exclusions for stated reasons, not gaps: no attempt is made to reconstruct either.

## Requested measurement runs

Measurements not available as a release are requested through the platform's published
access path. Each request is recorded here with the date, what was asked for, and the
identifier of the resulting released artifact once it is published — so that the gap
between "what the project needed" and "what the platform could release" is visible rather
than tacit.

### Request 1 — link-model parameter table

| Field | Value |
|---|---|
| Requested | 2026-12-09 |
| What was asked for | The link-model parameter table for the reference radio as a released artifact: modem rate, receiver sensitivity, frame timing, dwell, hop set, attempt limit, queue depth, fragmentation threshold, stale-packet timeout and concatenation limits, each with its declared origin and the validity envelope of the table. |
| Why it is needed | The model is table-driven by design: without a released table the module can only be run on invented numbers, and no result from it would be traceable. This is the first artifact the project needs and the first it cannot obtain from an existing release. |
| Outcome | **Open.** No released artifact carries it. |

**Known obstacle, recorded rather than worked around.** The table as the platform holds it
is keyed to a specific radio firmware release and cites configuration read back from an
individual device. Neither can appear in a public artifact, so a released version has to
drop both and state the operating point without them. That is a question for the platform
to answer, not something this project should resolve by obtaining the table another way.

This is the pilot's first substantive finding: a model built to be driven by released
tables found, at its first step, that the table it needs has not been shaped for release.
