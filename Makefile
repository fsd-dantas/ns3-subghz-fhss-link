# Convenience targets. The module itself is built inside an ns-3 tree; set NS3_DIR.
NS3_DIR ?= /opt/ns3/ns-3.49
MODULE  := subghz-fhss

.PHONY: help install build test format format-check clean

help:
	@echo "install       copy contrib/$(MODULE) into \$$NS3_DIR/contrib/"
	@echo "build         configure and build that ns-3 tree with tests and examples"
	@echo "test          run the module test suite"
	@echo "format        apply clang-format in place"
	@echo "format-check  fail if any file is not formatted"
	@echo ""
	@echo "NS3_DIR is $(NS3_DIR)"

install:
	@test -d "$(NS3_DIR)" || { echo "NS3_DIR=$(NS3_DIR) not found"; exit 1; }
	rm -rf "$(NS3_DIR)/contrib/$(MODULE)"
	cp -r contrib/$(MODULE) "$(NS3_DIR)/contrib/"

build: install
	cd "$(NS3_DIR)" && ./ns3 configure --enable-tests --enable-examples && ./ns3 build

test:
	cd "$(NS3_DIR)" && ./test.py -s $(MODULE)

format:
	find contrib -name '*.cc' -o -name '*.h' | xargs clang-format -i

format-check:
	find contrib -name '*.cc' -o -name '*.h' | xargs clang-format --dry-run --Werror

clean:
	rm -rf analysis/out
