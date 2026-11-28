# serenade-os

A custom 64-bit operating system built from scratch in C and Assembly.

## Features
- **Custom Two-Stage Bootloader:** Transitions the CPU from 16-bit Real Mode to 64-bit Long Mode (`boot.asm`, `stage2.asm`).
- **Memory Management:** BIOS memory map detection (E820).
- **Interrupts & Exceptions:** Custom IDT and CPU exception handlers
- **Interactive Shell:** Built-in basic command-line shell in kernel space.

## Roadmap
- [x] Two-stage 64-bit bootloader
- [x] BIOS memory mapping
- [x] CPU exception & interrupt handling
- [x] Basic interactive shell
- [ ] Physical & virtual memory manager (PMM/VMM)
- [ ] Filesystem support (FAT32 / VFS)

## Building & Running
Make sure you have `nasm`, `gcc`, `ld`, and `qemu-system-x86_64` installed:

## how to install
just do make run, iso file is coming soon

## License
Distributed under the MIT License. See `LICENSE` for more information.

## info
it doesnt boot on uefi yet(sad:[) and only on legacy bios, but i will try on making is
