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

_None yet._

## Requested measurement runs

Measurements not available as a release are requested through the platform's published
access path. Each request is recorded here with the date, what was asked for, and the
identifier of the resulting released artifact once it is published — so that the gap
between "what the project needed" and "what the platform could release" is visible rather
than tacit.

| Requested | What was asked for | Outcome |
|---|---|---|
| _none yet_ | | |
