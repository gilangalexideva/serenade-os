#include <stdint.h>
#include <stdarg.h>
//dont you dare read this
#define VGA ((volatile uint16_t *)0xB8000)
#define W 80
#define H 25

static int row, col;
static uint8_t color;

static inline void outb(uint16_t port, uint8_t v) {
	__asm__ volatile("outb %0, %1" : : "a"(v), "Nd"(port));
}

static inline uint8_t inb(uint16_t port) {
	uint8_t v;
	__asm__ volatile("inb %1, %0" : "=a"(v) : "nd"(port));
	return v;
}

static void cursor(void) {
	uint16_t p = row * W + col;
	outb(0x3D4, 14); outb(0x3D5, p >> 8);
	outb(0x3D4, 15); outb(0x3D5, p & 0xFF);
}

static void scroll(void) {
	for (int i = 0; i < W * (H - 1); i++) VGA[i] = VGA[i + W];
	for (int i = W * (H - 1); i < W * H; i++) VGA[i] = (color << 8) | ' ';
	row = H - 1;
}

void putc(char c) {
	if (c == '\n') { col = 0; row++; }
	else if (c == '\b') {
		if (col) { col--; VGA[row * W + col] = (color << 8) | ' '; }
	} else {
		VGA[row * W + col] = (color << 8) | (uint8_t)c;
		if (++col == W) { col = 0; row++; }
	}
	if (row == H) scroll();
	cursor();
}

void puts(const char *s) {while (*s) putc(*s++); }

void console_init(void) {
	color = 0x0F;
	for (int i = 0; i < W * H; i++) VGA[i] = (color << 8) | ' ';
	row = col = 0;
	cursor();
}

static void print_uint(uint64_t v, int base) {
	char buf[32];
	int i = 0;
	const char *d = "0123456789abcdef";
	if (!v) buf[i++] = '0';
	while (v) { buf[i++] = d[v % base]; v /= base; }
	while (i) putc(buf[--i]);
}

void kprintf(const char *f, ...) {
	va_list ap;
	va_start(ap, f);
	for (; *f; f++) {
		if (*f != '%') { putc(*f); continue; }
		switch (*++f) {
		case 'd': {
			int64_t v = va_arg(ap, int);
			if (v < 0) { putc('-'); v = -v; }
			print_uint(v, 10);
			break;
		}
		case 'u': print_uint(va_arg(ap, unsigned), 10); break;
		case 'x': print_uint(va_arg(ap, unsigned), 16); break;
		case 'p': puts("0x"); print_uint(va_arg(ap, uint64_t), 16); break;
		case 's': {
			const char *s = va_arg(ap, const char *);
			puts(s ? s : "(null)");
			break;
		}
		case 'c': putc((char)va_arg(ap, int)); break;
		case '%': putc('%'); break;
		}
	}
	va_end(ap);
}

struct idt_entry {
	uint16_t off_lo;
	uint16_t sel;
	uint8_t ist;
	uint8_t attr;
	uint16_t off_mid;
	uint32_t off_hi;
	uint32_t zero;
} __attribute__((packed));

struct idt_ptr {
	uint16_t limit;
	uint64_t base;
} __attribute__((packed));

struct regs {
	uint64_t r15, r14, r13, r12, r11, r10, r9, r8;
	uint64_t rbp, rdi, rsi, rdx, rcx, rbx, rax;
	uint64_t vec, err, rip, cs, rflags, rsp, ss;
};

extern uint64_t isr_table[48];
static struct idt_entry idt[256];

static const char *names[32] = {
	"divide error", "debug", "NMI", "Breakpoint", "OverFlow",
	"Bound range exceeded", "Invalid opcode", "Device not available",
	"double fault", "Copressor overrun", "Invalid TSS",
	"Segment not present", "Stack fault", "General protection fault",
	"Page vault", "Reserved", "x87 FP error", "Alignment shit check",
	"Machine check", "SIMD FP error", "Virtualization",
};
// this is proof im NOT copy pasting from ai yall jackass
void idt_init(void) {
	for (int i = 0; i < 48; i++) {
		uint64_t a = isr_table[i];
		idt[i].off_lo = a & 0xFFFF;
		idt[i].sel = 0x18;
		idt[i].ist = 0;
		idt[i].attr = 0x8E;
		idt[i].off_mid = (a >> 16) & 0xFFFF;
		idt[i].off_hi = a >> 32;
		idt[i].zero = 0;
	}
	struct idt_ptr p = { sizeof(idt) - 1, (uint64_t)idt };
	__asm__ volatile("lidt %0" : : "m"(p));
}
//im not kidding im going insane
//deer diari, tuday i lerned dat i Em a idi ot:]
//heres my signature, hetgkjdvskihdgjhjdfgiudf, now get the fuck out

static void pic_init(void) {
	outb(0x20, 0x11); outb(0xA0, 0x11);
	outb(0x21, 32); outb(0xA1, 40);
	outb(0x21, 4); outb(0xA1, 2);
	outb(0x21, 1); outb(0xA1, 1);
	outb(0x21, 0xFC); outb(0xA1, 0xFF);
}

static void pit_init(void) {
	uint32_t div = 1193182 / 100;
	outb(0x43, 0x36);
	outb(0x40, div & 0xFF);
	outb(0x40, div >> 8);
}

static volatile uint64_t ticks;
static int shift;

static const char keymap[128] = {
	0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
	'\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
	0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`',
	0, '\\', 'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0,
	'*', 0, ' ',
};

static const char keymap_shift[128] = {
	0, 27, '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '_', '+', '\b',
	'\t', 'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', '{', '}', '\n',
	0, 'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', ';', '"', '~',
	0, '|', 'Z', 'X', 'C', 'V', 'B', 'N', 'M', '<', '>', '?', 0,
	'*', 0, ' ',
};
// im not proud of what i just did:[
static volatile char kbuf[256];
static volatile uint8_t khead, ktail;
static void kpush(char c) {kbuf[khead++] = c; }
static char kgetc(void) {
	while (khead == ktail) __asm__ volatile("hlt");
	return kbuf[ktail++];
}

static void keyboard_irq(void) {
	uint8_t sc = inb(0x60);
	if (sc == 0x2A || sc == 0x36) { shift = 1; return; }
	if (sc == 0xAA || sc == 0xB6) {shift = 0; return; }
	if (sc & 0x80) return;
	char c = shift ? keymap_shift[sc] : keymap[sc];
	if (c) kpush(c);
}

static void irq_handler(struct regs *r) {
	uint8_t irq = r->vec - 32;
	if (irq == 0) ticks++;
	else if (irq == 1) keyboard_irq();
	if (irq >= 8) outb(0xA0, 0x20);
	outb(0x20, 0x20);
}

void exception_handler(struct regs *r) {
	if (r->vec >= 32) {
		irq_handler(r);
		return;
	}
	color = 0x4F;
	const char *n = (r->vec < 32 && names[r->vec]) ? names[r->vec] : "Unknown";
	kprintf("\n*** EXCEPTION %d: %s ***\n", (int)r->vec, n);
	kprintf("err=%x  rip=%p  cs=%x\n", (unsigned)r->err, r->rip, (unsigned)r->cs);
	kprintf("rax=%p  rbx=%p\n", r->rax, r->rbx);
	kprintf("rcx=%p  rdx=%p\n", r->rcx, r->rdx);
	kprintf("rsp=%p  rflags=%p\n", r->rsp, r->rflags);
	if (r->vec == 14) {
		uint64_t cr2;
		__asm__ volatile("mov %%cr2, %0" : "=r"(cr2));
		kprintf("cr2=%p\n", cr2);
	}
	for (;;) __asm__ volatile("cli; hlt");
}

static void read(char *buf, int max) {
	int n = 0;
	for (;;) {
		char c = kgetc();
		if (c == '\n') {
			putc('\n'); buf[n] = 0; return;
	       	}
		if (c == '\b') { if (n) { n--; putc('\b'); } continue; }
		if (c >= ' ' && n < max - 1) {buf[n++] = c; putc(c); }
	}
}

static int streq(const char *a, const char *b) {
	while (*a && *a == *b) { a++; b++; }
	return *a == *b;
}

static int starts(const char *s, const char *p) {
	while (*p) if (*s++ != *p++) return 0;
	return 1;
}

struct e820 {
	uint64_t base;
	uint64_t len;
	uint32_t type;
	uint32_t acpi;
} __attribute__((packed));

#define MEMMAP_COUNT (*(volatile uint32_t *)0x5000)
#define MEMMAP ((struct e820 *)0x5010)

#define PAGE_SIZE 4096
#define MAX_PAGES 262144

static uint8_t bitmap[MAX_PAGES / 8];
static uint64_t free_pages;

static void page_set(uint64_t p) { bitmap[p / 8] |= (1 << (p % 8)); }
static void page_clear(uint64_t p) { bitmap[p / 8] &= ~(1 << (p % 8)); }
static int page_used(uint64_t p) {return bitmap[p / 8] & (1 << (p % 8)); }

void pmm_init(void) {
	for (int i = 0; i < MAX_PAGES / 8; i++) bitmap[i] = 0xFF;
	free_pages = 0;
	for (uint32_t i = 0; i < MEMMAP_COUNT; i++) {
		struct e820 *e = &MEMMAP[i];
		if (e->type != 1) continue;
		uint64_t start = (e->base + PAGE_SIZE - 1) / PAGE_SIZE;
		uint64_t end = (e->base + e->len) / PAGE_SIZE;
		if (start < 256) start = 256;
		if (end > MAX_PAGES) end = MAX_PAGES;
		for (uint64_t p = start; p < end; p++) { page_clear(p); free_pages++; }
	}
}

void *alloc_page(void) {
	for (uint64_t i = 0; i < MAX_PAGES / 8; i++) {
		if (bitmap[i] == 0xFF) continue;
		for (int b = 0; b < 8; b++) {
			uint64_t p = i * 8 + b;
			if (!page_used(p)) {
				page_set(p);
				free_pages--;
				return (void *)(p * PAGE_SIZE);
			}
		}
	}
	return 0;
}

void free_page(void *addr) {
	uint64_t p = (uint64_t)addr / PAGE_SIZE;
	if (p < 256 || p >= MAX_PAGES || !page_used(p)) {
		return;
	}
	page_clear(p);
	free_pages++;
}

static void *alloc_pages(int n) {
	for (uint64_t p = 256; p + n <= MAX_PAGES; p++) {
		int ok = 1;
		for (int i = 0; i < n; i++) {
			if (page_used(p + i)) { ok = 0; p += i; break; }
		}
		if (ok) {
			for (int i = 0; i < n; i++) page_set(p + i);
			free_pages -= n;
			return (void *)(p * PAGE_SIZE);
		}
	}
	return 0;
}

struct block {
	uint64_t size;
	uint64_t free;
};

#define HEAP_PAGES 256

static char *heap_start, *heap_end;

static void heap_init(void) {
	heap_start = alloc_pages(HEAP_PAGES);
	heap_end = heap_start + HEAP_PAGES * PAGE_SIZE;
	struct block *b = (struct block *)heap_start;
	b->size = HEAP_PAGES * PAGE_SIZE - sizeof(struct block);
	b->free = 1;
}



void *kmalloc(uint64_t n) {
	if (!n) n = 16;
	n = (n + 15) & ~15ULL;
	for (char *p = heap_start; p < heap_end; ) {
		struct block *b = (struct block *)p;
		if (b->free && b->size >= n) {
			if (b->size >= n + sizeof(struct block) + 16) {
				struct block *rest = (struct block *)(p + sizeof(struct block) + n);
				rest->size = b->size - n - sizeof(struct block);
				rest->free = 1;
				b->size = n;
			}
			b->free = 0;
			return p + sizeof(struct block);
		}
		p += sizeof(struct block) + b->size;
	}
	return 0;
}

void kfree(void *ptr) {
	if (!ptr) return;
	struct block *b = (struct block *)((char *)ptr - sizeof(struct block));
	if ((char *)b < heap_start || (char *)b >= heap_end || b->free) {
		kprintf("kfree: bad free %p\n", (uint64_t)ptr);
		return;
	}
	b->free = 1;
	for (char *p = heap_start; p < heap_end; ) {
		struct block *a = (struct block *)p;
		char *next = p + sizeof(struct block) + a->size;
		if (a->free && next < heap_end && ((struct block *)next)->free) {
			a->size += sizeof(struct block) + ((struct block *)next)->size;
			continue;
		}
		p = next;
	}
}

static void cmd_mem(void) {
	static const char *types[] = {"?", "usable", "reserved", "ACPI reclaim", "ACPI NVS", "bad"};
	uint64_t total = 0;
	for (uint32_t i = 0; i < MEMMAP_COUNT; i++) {
		struct e820 *e = &MEMMAP[i];
		kprintf("%p - %p %s\n", e->base, e->base + e->len, e->type < 6 ? types[e->type] : "?");
		if (e->type == 1) total += e->len;
	}
	kprintf("usable: %u MB\n", (unsigned)(total / 1048576));
	kprintf("free pages: %u (%u MB)\n", (unsigned)free_pages, (unsigned)(free_pages * 4 / 1024));
}

static void cmd_memtest(void) {
	unsigned before = free_pages;
	void *a = alloc_page(), *b = alloc_page(), *c = alloc_page();
	kprintf("a=%p b=%p c=%p\n", (uint64_t)a, (uint64_t)b, (uint64_t)c);
	free_page(b);
	void *d = alloc_page();
	kprintf("d=%p (should equal b)\n", (uint64_t)d);
	free_page(a); free_page(c); free_page(d);
	kprintf("free before=%u after=%u\n", before, (unsigned)free_pages);
}

static void cmd_heap(void) {
	uint64_t used = 0, freeb = 0;
	int blocks = 0;
	for (char *p = heap_start; p < heap_end; ) {
		struct block *b = (struct block *)p;
		if (b->free) freeb += b->size; else used += b->size;
		blocks++;
		p += sizeof(struct block) + b->size;
	}
	kprintf("heap: %u bytes used, %u  free, %d blocks\n", (unsigned)used, (unsigned)freeb, blocks);
}

static void cmd_kmtest(void) {
	char *a = kmalloc(100);
	char *b = kmalloc(5000);
	char *c = kmalloc(20);
	kprintf("a=%p b=%p c=%p\n", (uint64_t)a, (uint64_t)b, (uint64_t)c);
	for (int i = 0; i < 100; i++) a[i] = i;
	kfree(b);
	char *d = kmalloc(4000);
	kprintf("d=%p (should equal b)\n", (uint64_t)d);
	kfree(a); kfree(c); kfree(d);
	cmd_heap();
}

static void shell(void) {
	char line[128];
	for (;;) {
		kprintf(">");
		read(line, sizeof line);
		if (!line[0]) continue;	
		if (streq(line, "help")) kprintf("-clear\n -echo\n -uptime\n -reboot\n -advance\n");	// not going to explain any of them cuz fuck you
		else if (streq(line, "advance")) kprintf("-mem\n -memtest\n -heap\n -kmtest\n");
		else if (streq(line, "clear")) console_init();
		else if (starts(line, "echo")) kprintf("%s\n", line + 5);
		else if (streq(line, "uptime")) kprintf("up %u s\n", (unsigned)(ticks /100));
		else if (streq(line, "reboot")) outb(0x64, 0xFE);
		else if (streq(line, "mem")) cmd_mem();
		else if (streq(line, "memtest")) cmd_memtest();
		else if (streq(line, "heap")) cmd_heap();
		else if (streq(line, "kmtest")) cmd_kmtest();
		else if (streq(line, "cheese")) kprintf("cheese\n"); // cheese bro
		else kprintf("unknown command, type help to list the command\n");
	}
}

extern char __bss_start[], __bss_end[];

static void clear_bss(void) {
	uint64_t n = __bss_end - __bss_start;
	char *p = __bss_start;
	__asm__ volatile("cld; rep stosb" : "+D"(p), "+c"(n) : "a"(0) : "memory");
}

__attribute__((section(".text.start")))
void kmain(void) {
	clear_bss();
	console_init();
	kprintf("boot into long mode...\n");
	kprintf("welcome to aquaos\n");
	idt_init();
	kprintf("IDT loaded\n");
	pic_init();
	pit_init();
	pmm_init();
	heap_init();
	__asm__ volatile("sti");
	shell();
}
