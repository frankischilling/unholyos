# Keep interactive accelerator selection separate from the test suite.
QEMU_WINDOWS ?= qemu-system-x86_64.exe
# A WSL device node can exist without granting this user KVM access.
# For Windows-mounted projects prefer the native SDL display when available.
ifneq ($(and $(WSL_INTEROP),$(filter /mnt/%,$(CURDIR)),$(filter run-qemu,$(MAKECMDGOALS))),)
ifneq ($(shell command -v "$(QEMU_WINDOWS)" 2>/dev/null),)
QEMU_ACCEL ?= whpx
endif
endif
QEMU_ACCEL ?= $(if $(wildcard /dev/kvm),kvm:tcg,tcg)
QEMU_PASTE_PORT ?=
QEMU_PASTE_ARGS = $(if $(QEMU_PASTE_PORT),-serial tcp:127.0.0.1:$(QEMU_PASTE_PORT)$(comma)server=on$(comma)wait=off)
comma := ,
RUN_ARGS = -audiodev "$(QEMU_AUDIODEV)" -cpu qemu64 -smp 1 -m 512 \
           -rtc clock=rt -boot d -cdrom "$<" -serial stdio $(QEMU_PASTE_ARGS)

.PHONY: run-qemu
ifeq ($(QEMU_ACCEL),whpx)
run-qemu: run-windows
else
run-qemu: $(RUN_ISO)
	$(QEMU) -machine pc,pcspk-audiodev=spk,accel=$(QEMU_ACCEL) \
	  $(RUN_ARGS)
endif

# Run from a Windows drive in WSL so both QEMU and Make see the same DVD.
.PHONY: run-windows
run-windows: $(RUN_ISO)
	"$(QEMU_WINDOWS)" -machine pc,pcspk-audiodev=spk \
	  -accel whpx,kernel-irqchip=off -display sdl $(RUN_ARGS)

.PHONY: host-paste
host-paste: $(BUILD)/Linux/HostPaste

$(BUILD)/Linux/HostPaste: Linux/HostPaste.cpp Kernel/SerialDev/HostPasteProtocol.UHPP Linux/VMwarePipe.hpp
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<
