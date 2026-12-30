ROOT := $(abspath .)
BUILD := $(ROOT)/../build/native
COMPAT_BUILD := $(ROOT)/../build/compat
PYTHON ?= python3
CC = clang
LD = ld.lld
SESSION_CFLAGS := -std=c11 -O2 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror
X11_MODULES := x11 xcomposite xdamage xrender xfixes xext xcursor
X11_CFLAGS := $(shell pkg-config --cflags $(X11_MODULES) 2>/dev/null)
X11_LIBS := $(shell pkg-config --libs $(X11_MODULES) 2>/dev/null)

.PHONY: all kernel initramfs compositor shell iso test security-test visual-profile-test readiness-build readiness-test native-session-contract-test clean
all: kernel initramfs

# First-party Reaper-governed cloud service host (C11 + SQLite).
CLOUD_SOURCE := $(ROOT)/services/ivhs_cloud
CLOUD_BUILD := $(ROOT)/../build/ivhs-cloud-core

cloud-core:
	cmake -S $(CLOUD_SOURCE) -B $(CLOUD_BUILD) -DCMAKE_BUILD_TYPE=Release
	cmake --build $(CLOUD_BUILD) --parallel

cloud-core-test: cloud-core
	ctest --test-dir $(CLOUD_BUILD) --output-on-failure


kernel:
	$(MAKE) -C kernel CC=$(CC) LD=$(LD)
	mkdir -p $(BUILD)
	cp kernel/build/kernel.elf $(BUILD)/kernel.elf

initramfs:
	mkdir -p $(BUILD)
	$(PYTHON) initramfs/mkinitramfs.py --root initramfs/root --output $(BUILD)/initramfs.cpio

compositor:
	if [ -d desktop/compositor/build/meson-private ]; then \
		meson setup --reconfigure desktop/compositor/build desktop/compositor; \
	else \
		meson setup desktop/compositor/build desktop/compositor; \
	fi
	meson compile -C desktop/compositor/build

shell:
	if [ -d desktop/shell/build/meson-private ]; then \
		meson setup --reconfigure desktop/shell/build desktop/shell; \
	else \
		meson setup desktop/shell/build desktop/shell; \
	fi
	meson compile -C desktop/shell/build

# Legacy Linux/X11 preview only. Duck-native Mora uses the DAK Wayland compositor
# socket and strict session handoff; the final Duck kernel still needs native output/input providers.
x11-compositor:
	@test -n "$(X11_LIBS)" || { echo "x11-compositor: install X11 Composite/Damage/Render/Fixes and Xcursor development packages" >&2; exit 1; }
	mkdir -p $(BUILD)
	$(CC) -std=c11 -O2 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -I../include $(X11_CFLAGS) \
		mora-x11.c desktop/cursor_provider.c -o $(BUILD)/duckos-mora-x11 $(X11_LIBS)

# Legacy host-preview supervisor: requires DISPLAY, X11, systemd --user and a browser.
# It is not the Duck-native session manager.
session:
	mkdir -p $(BUILD)
	$(CC) $(SESSION_CFLAGS) -Idesktop/session \
		desktop/session/main.c desktop/session/session_contract.c \
		-o $(BUILD)/duckos-session

session-test:
	mkdir -p $(BUILD)
	$(CC) $(SESSION_CFLAGS) -Idesktop/session \
		tests/test_session_contract.c desktop/session/session_contract.c \
		-o $(BUILD)/duckos-session-test
	$(BUILD)/duckos-session-test

# Versioned Mora handoff contract: validates a Duck-owned Wayland session
# independently of X11, systemd and the host window manager.
native-session-contract-test:
	mkdir -p $(BUILD)
	$(CC) $(SESSION_CFLAGS) -Idesktop/session \
		tests/test_native_session_contract.c desktop/session/native_session_contract.c \
		-o $(BUILD)/duckos-native-session-contract-test
	$(BUILD)/duckos-native-session-contract-test

iso:
	bash scripts/build-iso.sh

test: security-test readiness-test visual-profile-test native-session-contract-test
	$(PYTHON) -m unittest discover -s tests -v

services-test:
	PYTHONPATH=$(ROOT)/services $(PYTHON) -m unittest discover -s services/tests -v

security-test:
	mkdir -p $(BUILD)
	$(CC) -std=c11 -Wall -Wextra -Werror -I../foundation ../foundation/security.c tests/test_security_foundation.c -o $(BUILD)/security-test
	$(BUILD)/security-test

visual-profile-test:
	mkdir -p $(BUILD)
	$(CC) $(SESSION_CFLAGS) -I../foundation ../foundation/mora_visual_profile.c tests/test_mora_visual_profile.c -o $(BUILD)/mora-visual-profile-test
	$(BUILD)/mora-visual-profile-test

READINESS_BUILD := $(BUILD)/production-readiness

readiness-build:
	cmake -S production_readiness -B $(READINESS_BUILD) -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
	cmake --build $(READINESS_BUILD) --parallel

readiness-test: readiness-build
	ctest --test-dir $(READINESS_BUILD) --output-on-failure

clean:
	$(MAKE) -C kernel clean
	rm -rf $(BUILD) $(COMPAT_BUILD) desktop/compositor/build desktop/shell/build
