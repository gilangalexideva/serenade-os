CFLAGS = -ffreestanding -fno-pic -fno-pie -fno-stack-protector \
	 -mno-red-zone -mno-sse -mno-sse2 -mno-mmx -O2 -Wall -fno-tree-loop-distribute-patterns

all: disk.img

boot.bin: boot.asm
	nasm -f bin $< -o $@
stage2.bin: stage2.asm
	nasm -f bin $< -o $@
kernel.o: kernel.c
	gcc $(CFLAGS) -c $< -o $@
isr.o: isr.S
	gcc -c $< -o $@
kernel.elf: kernel.o isr.o  linker.ld
	ld -T linker.ld -nostdlib kernel.o isr.o -o $@
kernel.bin: kernel.elf
	objcopy -O binary $< $@
	truncate -s 16384 $@
disk.img: boot.bin stage2.bin kernel.bin
	cat boot.bin stage2.bin kernel.bin > $@
run: disk.img
	qemu-system-x86_64 -display gtk -drive format=raw,file=disk.img
clean:
	rm -f *.bin *.o *.elf disk.img
