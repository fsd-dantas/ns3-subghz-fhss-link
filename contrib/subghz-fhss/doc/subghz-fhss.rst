Sub-GHz frequency-hopping link model
------------------------------------

Model Description
*****************

The ``subghz-fhss`` module models a point-to-multipoint frequency-hopping link in the
902-928 MHz ISM band, with store-and-forward relays, at the spectral layer.

The module is **behavioural**: it reproduces observable link outcomes for a radio family
whose medium-access mechanism has no public specification, and it does not reconstruct
any vendor's firmware. The reference device used for calibration is stated in the
repository README together with the validity envelope of each parameter table.

Design
======

Five classes carry the model.

``SubGhzFhssLinkModel``
  Parameters of one table, loaded by ``FromParameters``. An unknown key aborts.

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

Not yet performed. The module is a skeleton at this revision.

.. note::

   The ``SpectrumPhy`` override signatures in ``subghz-fhss-spectrum-phy.h`` were written
   against the documented interface and must be reconciled with the target ns-3 release
   at the first build.
