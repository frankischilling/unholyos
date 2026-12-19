KERNEL_SERIAL_ASM := Kernel/SerialDev/SerialBoot.asm Kernel/SerialDev/Message.asm Kernel/SerialDev/Keyboard.asm Kernel/SerialDev/Mouse.asm
KERNEL_SERIAL_SRC := $(addprefix Kernel/SerialDev/,Message.UCPP Keyboard.UCPP Mouse.UCPP KUSB.UCPP KUSBXHCI.UCPP HDA.UCPP)
