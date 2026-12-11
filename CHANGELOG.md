# Changelog

All notable changes to this project are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses
[Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

### Added

- Target architecture for a model that serves an arbitrary network: class decomposition,
  the topology descriptor as a validated input, and receive levels behind an interface
  with two backends (`docs/architecture.md`).
- Phased roadmap with an exit criterion per phase, and the rules that keep the measurement
  dependency from becoming an entanglement (`ROADMAP.md`).
- Reproducible container build of the module over a pinned upstream release, with a
  continuous-integration job that builds and runs the suite on a clean runner, and
  publishes the image from the recipe (`Dockerfile`).
- Repository scaffold: licence, contribution and conduct policy, citation metadata,
  module skeleton with build files, test harness and example stub.

### Changed

- Scope widened from one point-to-multipoint link to arbitrary network shape, coexisting
  networks, heterogeneous devices and mobility, with levels either tabulated from
  measurement or computed from a propagation model (`README.md`, `docs/model.md`).

[Unreleased]: https://github.com/fsd-dantas/ns3-subghz-fhss-link/commits/main
