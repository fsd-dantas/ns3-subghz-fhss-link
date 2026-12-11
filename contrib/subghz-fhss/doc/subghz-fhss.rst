Sub-GHz frequency-hopping link model
------------------------------------

Model Description
*****************

The ``subghz-fhss`` module models frequency-hopping networks in the 902-928 MHz ISM band
at the spectral layer: coordinated access, store-and-forward relaying, and the coexistence
of independent networks sharing the band. Network shape is an input — a descriptor,
validated on load — rather than something a scenario program expresses in code.

The module is **behavioural**: it reproduces observable link outcomes for a radio family
whose medium-access mechanism has no public specification, and it does not reconstruct
any vendor's firmware. The reference device used for calibration is stated in the
repository README together with the validity envelope of each parameter table.

Design
======

Inputs
------

``SubGhzFhssParameterTable``
  A table of parameters, each declaring its origin (``datasheet``, ``profile``,
  ``nominal`` or ``calibrated``), with the table's identifier, validity envelope and
  calibration mark. An origin is required by the syntax, not by convention. A parameter
  this version does not implement is refused rather than ignored, so that a table written
  for a later version cannot be silently half-applied.

``SubGhzFhssRadioProfile``, ``SubGhzFhssMacProfile``, ``SubGhzFhssScheduleProfile``
  Behaviour, split by scope: a class of device, a medium-access configuration, and a
  network's channel plan and hopping. The split is what allows two unlike radios in one
  scenario.

``SubGhzFhssLinkTable``
  Directed per-pair levels, each entry declaring its own origin. Reciprocity is not
  granted by the format.

``SubGhzFhssTopologyDescriptor``
  Networks, devices, roles, the parent relation and the source of receive levels. Carries
  no provenance: it states what to build, not what was measured.

``SubGhzFhssValidateTopology``
  Collects every reason a descriptor cannot be built, each message naming the offending
  input. A descriptor it passes is runnable.

Model
-----

``FhssHopSequence``
  Maps simulation time to the occupied channel. This is the object a wideband capture
  measures directly, so it is kept separable: a measured sequence can replace a nominal
  one without touching the PHY or the MAC.

``SubGhzFhssSpectrumValueHelper``
  Transmit and noise power spectral density over the sub-GHz channel plan. Mainline ns-3
  provides no sub-GHz density for this band.

``SubGhzFhssSpectrumPhy``
  Transmission on the channel the sequence gives, frames that never cross a dwell
  boundary, and a frame outcome computed from received power and interference.

``SubGhzFhssNetDevice``
  Queueing, concatenation, per-hop automatic repeat request, discard by waiting time and
  layer-2 store-and-forward relaying.

Loaders and validators come in two forms: one that returns the reason it refused, and one
that aborts with it. A loader that only aborts cannot have its refusals tested, since the
first refusal ends the process.

Scope and Limitations
=====================

* Parameters marked ``nominal`` in a table have not been measured. A result outside a
  table's declared envelope is not a result of this model.
* Fragmentation is not modelled; frames above the configured threshold are counted and
  dropped.
* Duplicate delivery caused by a lost acknowledgement is not modelled.
* Adaptive data rate is not modelled.

Usage
*****

Copy ``contrib/subghz-fhss`` into an ns-3 source tree and build with tests and examples
enabled. See the repository README.

Validation
**********

Not yet performed. The input layer is implemented and tested; the model layer is not.
The claims this module is built to settle, and the condition that would refute each, are
registered in ``docs/hypotheses.md`` of the repository.
