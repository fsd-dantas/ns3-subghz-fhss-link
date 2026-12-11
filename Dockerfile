# syntax=docker/dockerfile:1
#
# A build of the subghz-fhss module that anyone can reproduce.
#
# The image is built from this recipe and from a pinned upstream release. It is never
# captured from a machine someone configured by hand: an image made that way carries
# whatever else was on that machine, and no reader can audit what that was.
#
#   docker build -t subghz-fhss .
#   docker run --rm subghz-fhss                  # run the module's test suite
#   docker run --rm -it subghz-fhss bash         # a shell in the configured tree
#
# Pass --build-arg NS3_VERSION=<x.y> to build against another upstream release.

FROM ubuntu:24.04 AS ns3

ARG NS3_VERSION=3.49
ENV DEBIAN_FRONTEND=noninteractive

# Build dependencies of ns-3, without recommends so that the set is the stated one.
RUN apt-get update \
 && apt-get install -y --no-install-recommends \
      bzip2 \
      ca-certificates \
      cmake \
      g++ \
      libgsl-dev \
      libsqlite3-dev \
      libxml2-dev \
      ninja-build \
      pkg-config \
      python3 \
      python3-dev \
      wget \
 && rm -rf /var/lib/apt/lists/*

# The tree lives at a version-independent path, so that nothing downstream of here has to
# know the release number; the number itself is recorded for whoever asks later.
WORKDIR /opt/ns3
# The decompressor is named rather than left to tar, which prefers lbzip2 when it may
# choose and then fails if lbzip2 is not installed.
RUN wget -q "https://www.nsnam.org/releases/ns-${NS3_VERSION}.tar.bz2" \
 && tar --use-compress-program=bzip2 -xf "ns-${NS3_VERSION}.tar.bz2" \
 && mv "ns-${NS3_VERSION}" current \
 && rm "ns-${NS3_VERSION}.tar.bz2" \
 && echo "${NS3_VERSION}" > /opt/ns3/NS3_VERSION

ENV NS3_DIR=/opt/ns3/current


FROM ns3 AS build

# Only the modules this one needs, and their transitive dependencies, which ns-3 resolves.
# A restricted set roughly halves the build and keeps the image small enough to pull.
ARG NS3_MODULES="subghz-fhss;internet;applications;flow-monitor;stats;propagation;mobility;spectrum"

COPY contrib/subghz-fhss /opt/ns3/current/contrib/subghz-fhss

WORKDIR /opt/ns3/current
RUN ./ns3 configure \
      --enable-tests \
      --enable-examples \
      --enable-modules "${NS3_MODULES}" \
      -d optimized \
 && ./ns3 build

# The suite is run at build time as well, so that a tagged image is known to have passed it.
RUN ./test.py -s subghz-fhss

CMD ["./test.py", "-s", "subghz-fhss"]
