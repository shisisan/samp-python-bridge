# Makefile for samp-python-bridge
# Mirrors the Southclaws boilerplate makefile style

DOCKER_IMAGE := maddinat0r/debian-samp

# ── Setup ─────────────────────────────────────────────────────────────────────

test-setup:
	cd test && sampctl server ensure
	sampctl package ensure

# ── Build ─────────────────────────────────────────────────────────────────────

build-native:
	mkdir -p build
	cd build && cmake .. && make

build-container:
	docker run --rm -v $(shell pwd):/samp-python-bridge -w /samp-python-bridge \
		$(DOCKER_IMAGE) bash -c \
		"apt-get install -y libzmq3-dev:i386 > /dev/null && \
		 mkdir -p build && cd build && cmake .. && make"

# ── Test ──────────────────────────────────────────────────────────────────────

test-native:
	sampctl package build
	sampctl server run

test-container:
	sampctl package build
	sampctl server run --container

# ── Python ────────────────────────────────────────────────────────────────────

python-setup:
	pip install -r python/requirements.txt

python-run:
	cd python && python server.py

.PHONY: test-setup build-native build-container test-native test-container python-setup python-run
