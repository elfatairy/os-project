#include <inc/lib.h>

#define WORKERS_READY 14
#define WORKERS_RELEASED (WORKERS_READY + 1)
#define PRESSURE_PAGES (myEnv->page_WS_max_size + 1)

void _main(void)
{
	volatile uint8 *pages;
	uint32 i;
	uint32 bytes = PRESSURE_PAGES * PAGE_SIZE;

	pages = (volatile uint8 *)malloc(bytes);
	if (pages == NULL)
		panic("Free-RAM worker: could not allocate %u bytes", bytes);

	for (i = 0; i < PRESSURE_PAGES; ++i)
		pages[i * PAGE_SIZE] = (uint8)((i * 37 + 11) & 0xFF);

	/* Keep pressure from overlapping workers while they fill memory. */
	inctst();
	while (gettst() < WORKERS_RELEASED)
		;

	for (i = 0; i < PRESSURE_PAGES; ++i)
	{
		uint8 expected = (uint8)((i * 37 + 11) & 0xFF);
		if (pages[i * PAGE_SIZE] != expected)
			panic("Free-RAM worker: data mismatch at page %u", i);
	}

	inctst();
}
