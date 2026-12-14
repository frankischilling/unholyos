# Keep interactive accelerator selection separate from the test suite.
RUN_ISO ?= $(ISO)
QEMU_ACCEL ?= $(if $(wildcard /dev/kvm),kvm:tcg,tcg)
QEMU_WINDOWS ?= qemu-system-x86_64.exe
RUN_ARGS = -audiodev "$(QEMU_AUDIODEV)" -cpu qemu64 -smp 1 -m 512 \
           -rtc clock=rt -boot d -cdrom "$<" -serial stdio

run: $(RUN_ISO)
	$(QEMU) -machine pc,pcspk-audiodev=spk,accel=$(QEMU_ACCEL) \
	  $(RUN_ARGS)

# Run from a Windows drive in WSL so both QEMU and Make see the same DVD.
.PHONY: run-windows
run-windows: $(RUN_ISO)
	"$(QEMU_WINDOWS)" -machine pc,pcspk-audiodev=spk \
	  -accel whpx,kernel-irqchip=off -display sdl $(RUN_ARGS)
