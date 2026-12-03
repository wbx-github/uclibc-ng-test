/* dlopen() of a plugin must not grow the heap of an object it shares with
   a resident one.  libleakresident.so stays loaded and needs libleakdep.so;
   libleakplugin.so needs libleakresident.so and is opened and closed over
   and over.  Each dlopen() of the plugin used to add a node for libleakdep
   to the rtld_local list of libleakresident, freed only when that is
   unloaded.  */

#include <features.h>

/* rtld_local is uClibc-ng's, and mallinfo() tells how much of the heap is
   in use; uClibc-ng has it with MALLOC_STANDARD only.  */
#if !defined __UCLIBC__ || !defined __MALLOC_STANDARD__

#include <stdio.h>
int
main (void)
{
	puts("needs uClibc-ng with MALLOC_STANDARD, for mallinfo()");
	return 23;			/* SKIP */
}

#else

#include <dlfcn.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>

#define CYCLES 1000

/* Opens the plugin, calls through it into libleakresident and libleakdep,
   and closes it.  */
static void cycle(int n)
{
	int i;

	for (i = 0; i < n; i++) {
		void *plugin;
		int (*plugin_func)(int);

		plugin = dlopen("libleakplugin.so", RTLD_LAZY | RTLD_LOCAL);
		if (!plugin) {
			fprintf(stderr, "Could not open libleakplugin.so: %s\n", dlerror());
			exit(1);
		}
		plugin_func = dlsym(plugin, "plugin_func");
		if (!plugin_func) {
			fprintf(stderr, "Could not locate symbol 'plugin_func': %s\n", dlerror());
			exit(1);
		}
		if (plugin_func(i) != 2 * i) {
			fprintf(stderr, "plugin_func(%d) returned %d\n", i, plugin_func(i));
			exit(1);
		}
		dlclose(plugin);
	}
}

int main(void)
{
	int before, after;

	if (!dlopen("libleakresident.so", RTLD_LAZY | RTLD_LOCAL)) {
		fprintf(stderr, "Could not open libleakresident.so: %s\n", dlerror());
		exit(1);
	}

	cycle(CYCLES);	/* settles what is allocated once */
	before = mallinfo().uordblks;
	cycle(CYCLES);
	after = mallinfo().uordblks;

	printf("%d cycles: heap in use %d -> %d bytes\n", CYCLES, before, after);
	/* A leaked node is a malloc'ed pair of pointers, 8 bytes and more.  */
	if (after - before >= CYCLES) {
		printf("dlopen() leaks %d bytes per cycle\n", (after - before) / CYCLES);
		return EXIT_FAILURE;
	}
	return EXIT_SUCCESS;
}

#endif
