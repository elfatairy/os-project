#include <inc/lib.h>

#define FREE_RAM_WORKERS 14
#define PRESSURE_WS_SIZE __PWS_MAX_SIZE

void _main(void)
{
	int32 env_ids[FREE_RAM_WORKERS];
	int i;
	uint32 initial_free_frames = sys_calculate_free_frames();
	uint32 requested_pages = FREE_RAM_WORKERS * (PRESSURE_WS_SIZE + 1);

	rsttst();
	if (initial_free_frames >= requested_pages)
		panic("Free-RAM test needs more workers: %u free frames",
				initial_free_frames);

	cprintf("Free-RAM test: starting %d workers with %d-page working sets (%u free frames)\n",
			FREE_RAM_WORKERS, PRESSURE_WS_SIZE, initial_free_frames);

	for (i = 0; i < FREE_RAM_WORKERS; ++i)
	{
		env_ids[i] = sys_create_env(
				"tst_freeRAM_2",
				PRESSURE_WS_SIZE,
				myEnv->page_2nd_WS_size,
				myEnv->percentage_of_WS_pages_to_be_removed);
		if (env_ids[i] < 0)
			panic("Free-RAM test: could not create worker %d (error %d)",
					i, env_ids[i]);
	}

	for (i = 0; i < FREE_RAM_WORKERS; ++i)
		sys_run_env(env_ids[i]);

	/* Workers wait here after filling their working sets. */
	while (gettst() < FREE_RAM_WORKERS)
		;

	/* Release all workers to check their data after eviction and reload. */
	inctst();
	while (gettst() < (2 * FREE_RAM_WORKERS + 1))
		;

	cprintf("Free-RAM test passed: workers preserved their data after reclamation\n");
}
