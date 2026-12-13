KERNEL_SERIAL_ASM := Kernel/SerialDev/SerialBoot.asm Kernel/SerialDev/Mouse.asm
KERNEL_SERIAL_SRC := $(addprefix Kernel/SerialDev/,Message.cpp Keyboard.cpp Mouse.cpp)
