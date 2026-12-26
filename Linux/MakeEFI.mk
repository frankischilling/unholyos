EFI_CXX ?= clang++-20
EFI_DIR := $(BUILD)/EFI/BOOT
EFI_APP := $(EFI_DIR)/BOOTX64.EFI
EFI_OBJ := $(BUILD)/EFI/BootEFI

.PHONY: efi test-usb-hid test-ahci test-efi-screen test-efi-memory

$(BUILD)/Linux/TestEFIMemory: Linux/TestEFIMemory.cpp Adam/Opt/Boot/EFIMemory.UHPP
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<

test-efi-memory: $(BUILD)/Linux/TestEFIMemory
	$<

test: test-efi-memory test-hda

.PHONY: test-hda
$(BUILD)/Linux/TestHDA: Linux/TestHDA.cpp Kernel/SerialDev/HDA.UHPP
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<

test-hda: $(BUILD)/Linux/TestHDA
	$<

$(BUILD)/Linux/TestEFIScreen: Linux/TestEFIScreen.cpp Adam/Gr/GrScrnEFI.UHPP
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<

test-efi-screen: $(BUILD)/Linux/TestEFIScreen
	$<

test: test-efi-screen

$(BUILD)/Linux/TestAHCI: Linux/TestAHCI.cpp Kernel/BlkDev/DskAHCI.UHPP Kernel/BlkDev/DskAHCIImage.UHPP
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<

test-ahci: $(BUILD)/Linux/TestAHCI
	$<

test: test-ahci

$(BUILD)/Linux/TestUSB: Linux/TestUSB.cpp Kernel/SerialDev/KUSB.UHPP \
    Kernel/SerialDev/KUSBStorage.UHPP Kernel/SerialDev/KUSBVideo.UHPP \
    Kernel/SerialDev/KUSBW541.UHPP Kernel/SerialDev/Mouse.UHPP Kernel/SerialDev/Keyboard.UHPP
	mkdir -p $(@D)
	$(HOSTCXX) $(HOSTCXXFLAGS) -o $@ $<

test-usb-hid: $(BUILD)/Linux/TestUSB
	$<

test: test-usb-hid

efi: $(EFI_APP)

.PHONY: efi-usb-debug efi-hd efi-hd-usb-debug
efi-hd-usb-debug: $(EFI_DIR)/BOOTX64-HD-USB.EFI
efi-hd: $(EFI_DIR)/BOOTX64-HD.EFI $(HDD_IMAGE)

$(EFI_OBJ)-HD.obj: private EFI_DEFINES := -DEFI_HARD_DRIVE
$(EFI_OBJ)-HD.asm.obj: Adam/Opt/Boot/BootEFI.asm Kernel/KernelA.inc $(HDD_KERNEL)
	mkdir -p $(@D)
	$(NASM) -f win64 -DEFI_ISO='"$(HDD_KERNEL)"' $< -o $@

efi-usb-debug: $(EFI_DIR)/BOOTX64-USB.EFI

$(EFI_OBJ)-USB.obj: private EFI_DEFINES := -DEFI_USB_PANEL
$(EFI_OBJ)-HD-USB.obj: private EFI_DEFINES := -DEFI_HARD_DRIVE -DEFI_USB_PANEL
$(EFI_OBJ).obj $(EFI_OBJ)-USB.obj $(EFI_OBJ)-HD.obj $(EFI_OBJ)-HD-USB.obj: Adam/Opt/Boot/BootEFI.UCPP Kernel/BootEFI.UHPP Adam/Opt/Boot/EFIMemory.UHPP Adam/Opt/Boot/BootDVD.UHPP
	mkdir -p $(@D)
	$(EFI_CXX) -x c++ -std=c++20 -target x86_64-pc-windows-msvc -Os -Wall -Wextra -Werror \
	  -ffreestanding -fno-exceptions -fno-rtti -fno-stack-protector -mno-red-zone $(EFI_DEFINES) -c $< -o $@

$(EFI_OBJ).asm.obj: Adam/Opt/Boot/BootEFI.asm Kernel/KernelA.inc $(ISO)
	mkdir -p $(@D)
	$(NASM) -f win64 -DEFI_ISO='"$(ISO)"' $< -o $@

$(EFI_APP): $(EFI_OBJ).obj $(EFI_OBJ).asm.obj
$(EFI_DIR)/BOOTX64-USB.EFI: $(EFI_OBJ)-USB.obj $(EFI_OBJ).asm.obj
$(EFI_DIR)/BOOTX64-HD.EFI: $(EFI_OBJ)-HD.obj $(EFI_OBJ)-HD.asm.obj
$(EFI_DIR)/BOOTX64-HD-USB.EFI: $(EFI_OBJ)-HD-USB.obj $(EFI_OBJ)-HD.asm.obj
$(EFI_APP) $(EFI_DIR)/BOOTX64-USB.EFI $(EFI_DIR)/BOOTX64-HD.EFI $(EFI_DIR)/BOOTX64-HD-USB.EFI:
	mkdir -p $(@D)
	$(LD) -mi386pep --subsystem 10 --image-base 0x30000000 -e EfiMain -s -o $@ $^
