/* getcontext, makecontext, setcontext and swapcontext: return from getcontext,
   more than eight arguments, uc_link, switching back and forth, floating
   point and the signal mask.
   Licensed under the LGPL v2.1, see COPYING.LIB.  */
#include <features.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined __UCLIBC__ && !defined __UCLIBC_HAS_CONTEXT_FUNCS__
int main (void)
{
	puts ("context functions not built, skipped");
	return 23;
}
#else
#include <ucontext.h>

#define STACK_SIZE (64 * 1024)

static ucontext_t ctx_main, ctx_a, ctx_b, ctx_link;
static char stack_a[STACK_SIZE] __attribute__ ((aligned (16)));
static char stack_b[STACK_SIZE] __attribute__ ((aligned (16)));
static char stack_l[STACK_SIZE] __attribute__ ((aligned (16)));
static int errors;
static volatile int step;
static long args_seen[12];

#define CHECK(cond) do { if (!(cond)) { \
	printf ("FAIL line %d: %s\n", __LINE__, #cond); errors++; } } while (0)

/* Twelve arguments: more than the eight that fit in registers.  */
static void many (long a0, long a1, long a2, long a3, long a4, long a5,
		  long a6, long a7, long a8, long a9, long a10, long a11)
{
	long v[12] = { a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11 };
	memcpy (args_seen, v, sizeof v);
	step = 10;
	/* returns through uc_link to ctx_main */
}

static volatile double fa;

static void ping (void)
{
	int i;
	double d = 1.5;
	for (i = 0; i < 3; i++) {
		step++;
		d *= 2.0;
		if (swapcontext (&ctx_a, &ctx_main) != 0)
			errors++;
	}
	fa = d;
}

static void last (void)
{
	step = 100;
}

int main (void)
{
	volatile int got = 0;
	volatile double keep = 3.25;
	sigset_t set, cur;
	int i;

	/* getcontext returns 0, and again after setcontext.  */
	CHECK (getcontext (&ctx_main) == 0);
	if (!got) {
		got = 1;
		keep = 3.25;
		setcontext (&ctx_main);
		CHECK (0);
	}
	CHECK (got == 1);
	CHECK (keep == 3.25);

	/* Twelve arguments, return through uc_link.  */
	CHECK (getcontext (&ctx_b) == 0);
	ctx_b.uc_stack.ss_sp = stack_b;
	ctx_b.uc_stack.ss_size = sizeof stack_b;
	ctx_b.uc_link = &ctx_main;
	makecontext (&ctx_b, (void (*) (void)) many, 12,
		     1L, 2L, 3L, 4L, 5L, 6L, 7L, 8L, 9L, 10L, 11L, 12L);
	step = 0;
	CHECK (swapcontext (&ctx_main, &ctx_b) == 0);
	CHECK (step == 10);
	for (i = 0; i < 12; i++)
		if (args_seen[i] != i + 1) {
			printf ("FAIL argument %d is %ld\n", i, args_seen[i]);
			errors++;
		}

	/* Swap back and forth; floating point survives the switches.  */
	CHECK (getcontext (&ctx_a) == 0);
	ctx_a.uc_stack.ss_sp = stack_a;
	ctx_a.uc_stack.ss_size = sizeof stack_a;
	ctx_a.uc_link = &ctx_main;
	makecontext (&ctx_a, ping, 0);
	step = 0;
	for (i = 1; i <= 3; i++) {
		keep = 0.5 * i;
		CHECK (swapcontext (&ctx_main, &ctx_a) == 0);
		CHECK (step == i);
		CHECK (keep == 0.5 * i);
	}
	CHECK (swapcontext (&ctx_main, &ctx_a) == 0);
	CHECK (fa == 12.0);

	/* The signal mask belongs to the context.  */
	sigemptyset (&set);
	sigaddset (&set, SIGUSR1);
	CHECK (sigprocmask (SIG_BLOCK, &set, NULL) == 0);
	CHECK (getcontext (&ctx_link) == 0);
	ctx_link.uc_stack.ss_sp = stack_l;
	ctx_link.uc_stack.ss_size = sizeof stack_l;
	ctx_link.uc_link = &ctx_main;
	makecontext (&ctx_link, last, 0);
	CHECK (sigprocmask (SIG_UNBLOCK, &set, NULL) == 0);
	CHECK (swapcontext (&ctx_main, &ctx_link) == 0);
	CHECK (step == 100);
	CHECK (sigprocmask (SIG_SETMASK, NULL, &cur) == 0);
	CHECK (!sigismember (&cur, SIGUSR1));

	if (errors)
		return 1;
	puts ("OK");
	return 0;
}
#endif
