# VMware Workstation is the interactive default. Tests still use QEMU.
VMWARE_DIR ?= VMs
VMWARE_UI ?= gui
VMWARE_PASTE_PIPE ?=
VMWARE_DVD_IDE ?= 1:0
VMWARE_CPU_ARGS = $(if $(VMWARE_CPUS),--cpus "$(VMWARE_CPUS)")
ifdef WSL_INTEROP
VMRUN ?= /mnt/c/Program Files (x86)/VMware/VMware Workstation/vmrun.exe
vmx_path = $(shell wslpath -a -w "$(VMWARE_DIR)/$(1)/Boot.vmx")
else
VMRUN ?= vmrun
vmx_path = $(VMWARE_DIR)/$(1)/Boot.vmx
endif

.PHONY: vmware vmware-hd vmware-reference run-vmware run-vmware-hd run-vmware-reference
ifeq ($(origin QEMU_ACCEL),undefined)
run: run-vmware
else
run: run-qemu
endif

VMWARE_TOOL := $(BUILD)/Linux/VMware
$(VMWARE_TOOL): Linux/VMware.cpp Linux/VMware.hpp
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<

RUN_ISO ?= $(ISO)
vmware: $(VMWARE_TOOL) $(RUN_ISO)
	$(VMWARE_TOOL) $(VMWARE_CPU_ARGS) dvd "$(RUN_ISO)" "$(VMWARE_DIR)/UnholyOS-DVD" "$(VMWARE_PASTE_PIPE)" "$(VMWARE_DVD_IDE)"

vmware-reference: $(VMWARE_TOOL)
	$(VMWARE_TOOL) $(VMWARE_CPU_ARGS) stock "$(TEMPLEOS_REFERENCE_ISO)" "$(VMWARE_DIR)/TempleOS-DVD" "" "$(VMWARE_DVD_IDE)"

# Keep the C: kernel out of the normal D: hard-drive build.
vmware-hd: $(VMWARE_TOOL)
	$(MAKE) BUILD="$(BUILD)/ide-c" HDD_BOOT_LETTER=C hard-drive
	$(VMWARE_TOOL) $(VMWARE_CPU_ARGS) disk "$(BUILD)/ide-c/unholyos-hd.img" "$(VMWARE_DIR)/UnholyOS" "$(VMWARE_PASTE_PIPE)"

run-vmware: vmware
	"$(VMRUN)" -T ws start "$(call vmx_path,UnholyOS-DVD)" $(VMWARE_UI)

run-vmware-hd: vmware-hd
	"$(VMRUN)" -T ws start "$(call vmx_path,UnholyOS)" $(VMWARE_UI)

run-vmware-reference: vmware-reference
	"$(VMRUN)" -T ws start "$(call vmx_path,TempleOS-DVD)" $(VMWARE_UI)

$(BUILD)/Linux/TestVMwareMP: Linux/TestVMwareMP.cpp Linux/TestMPVector.hpp Linux/VMware.hpp \
                             Linux/TestTaskStack.hpp Kernel/KernelA.UHPP
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<

.PHONY: test-vmware-mp
test-vmware-mp: $(BUILD)/Linux/TestVMwareMP
	$< "$(or $(VMWARE_CPUS),1)" "$(VMWARE_DIR)/UnholyOS-DVD"/*.vmem "$(VMWARE_DIR)/TempleOS-DVD"/*.vmem

$(BUILD)/Linux/TestVMwareSnd: Linux/TestVMwareSnd.cpp Linux/BootMedia.hpp
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<

.PHONY: vmware-snd test-vmware-snd
vmware-snd: $(BUILD)/Linux/TestVMwareSnd $(VMWARE_TOOL) $(BUILD)/snd-wave-test.iso
	$< prepare "$(TEMPLEOS_REFERENCE_ISO)" "$(BUILD)/snd-reference.iso"
	$(VMWARE_TOOL) stock "$(BUILD)/snd-reference.iso" "$(VMWARE_DIR)/TempleOS-Snd"
	$(VMWARE_TOOL) dvd "$(BUILD)/snd-wave-test.iso" "$(VMWARE_DIR)/UnholyOS-Snd"

test-vmware-snd: $(BUILD)/Linux/TestVMwareSnd
	$< compare "$(VMWARE_DIR)/TempleOS-Snd/serial.log" "$(VMWARE_DIR)/UnholyOS-Snd/serial.log"
