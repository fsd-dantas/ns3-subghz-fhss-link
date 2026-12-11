# Contributing

Thank you for considering a contribution. This module is research software: the bar for
a change is not only that it works, but that a reader can tell where every number in it
came from.

## Ground rules

**Parameters never live in the source.** Topology, levels, timing and radio behaviour
arrive from parameter tables. A pull request that hard-codes a value in C++ will be asked
to move it to a table, even when the value is correct.

**Every parameter declares its provenance.** One of `datasheet`, `profile`, `nominal` or
`calibrated` — see the README. A new parameter without a declared origin is incomplete.

**A calibration creates a new table, it never edits an old one.** Earlier results must
stay reproducible. New values mean a new table identifier.

**Claims stay inside the envelope.** If a change extends the model beyond the rates,
margins or packet sizes a table was established over, say so in the pull request and
update the envelope.

**The model is behavioural.** Please do not add code or comments asserting that the module
reproduces any vendor's firmware, protocol internals or proprietary mechanism. Describe
what is reproduced in terms of observable link behaviour.

## Code

The module follows ns-3 coding conventions so that parts of it can be offered upstream:

- `clang-format` with the ns-3 configuration in `.clang-format`; run `make format`
  before opening a pull request. Continuous integration pins **clang-format 23.1.5**
  (`pip install 'clang-format==23.1.5'`); other versions format differently, so use
  that one or expect the check to disagree with you
- Doxygen comments on every public class and method
- Prefer `NS_ABORT_MSG_IF` with a message naming the offending input over a silent default
- New behaviour comes with a test case in `contrib/subghz-fhss/test/`

Comments and identifiers in English.

## Tests

Needing no compiler or ns-3 tree on your machine:

```sh
make image-test
```

Or, in a tree you already keep:

```sh
cd "$NS3_DIR" && ./ns3 build && ./test.py -s subghz-fhss
```

Continuous integration runs the same build on a clean runner, so a change that depends on
something installed only on your machine fails there rather than reaching anyone else.

A change to the model must either keep existing traces identical or explain in the pull
request why the trace changed. Determinism matters: the same seed and run number must
produce the same trace.

## Pull requests

Keep them small and single-purpose. Describe the change, the reason, and what you ran.
If the change is driven by a measurement, reference the released artifact it came from.

## Reporting problems

Please open an issue describing what you expected, what happened, the ns-3 version, and
the parameter table in use. For a wrong-result report, include the seed and run number.
