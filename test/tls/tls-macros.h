/* Macros to support TLS testing in times of missing compiler support.  */

#define COMMON_INT_DEF(x) \
  __asm__ (".tls_common " #x ",4,4")
/* XXX Until we get compiler support we don't need declarations.  */
#define COMMON_INT_DECL(x)

/* XXX This definition will probably be machine specific, too.  */
#define VAR_INT_DEF(x) \
  __asm__ (".section .tdata\n\t"						      \
       ".globl " #x "\n"						      \
       ".balign 4\n"							      \
       #x ":\t.long 0\n\t"						      \
       ".size " #x ",4\n\t"						      \
       ".previous")
/* XXX Until we get compiler support we don't need declarations.  */
#define VAR_INT_DECL(x)

#ifdef __aarch64__
#include <tls-macros-aarch64.h>
#endif

#ifdef __alpha__
#include <tls-macros-alpha.h>
#endif

#if defined(__arc__) || defined(__ARC64_ARCH32__)
#include <tls-macros-arc.h>
#endif

#ifdef __arm__
#ifdef __thumb__
#include <tls-macros-thumb.h>
#else
#include <tls-macros-arm.h>
#endif
#endif

#ifdef __csky__
#include <tls-macros-csky.h>
#endif

#ifdef __hppa__
#include <tls-macros-hppa.h>
#endif

#ifdef __i386__
#include <tls-macros-i386.h>
#endif

#ifdef __ia64__
#include <tls-macros-ia64.h>
#endif

#ifdef __m68k__
#include <tls-macros-m68k.h>
#endif

#ifdef __metag__
#include <tls-macros-metag.h>
#endif

#ifdef __microblaze__
#include <tls-macros-microblaze.h>
#endif

#ifdef __kvx__
#include <tls-macros-kvx.h>
#endif

#ifdef __nds32__
#include <tls-macros-nds32.h>
#endif

#ifdef __loongarch__
#include <tls-macros-loongarch.h>
#endif

#ifdef __mips__
#include <tls-macros-mips.h>
#endif

#ifdef __nios2__
#include <tls-macros-nios2.h>
#endif

#if defined(__powerpc__) && !defined(__powerpc64__)
#include <tls-macros-powerpc.h>
#endif

#if defined(__powerpc__) && defined(__powerpc64__)
#include <tls-macros-powerpc64.h>
#endif

#ifdef __riscv
#include <tls-macros-riscv.h>
#endif

#ifdef __s390x__
#include <tls-macros-s390.h>
#endif

#ifdef __sh__
#include <tls-macros-sh.h>
#endif

#ifdef __sparc__
#include <tls-macros-sparc.h>
#endif

#ifdef __x86_64__
#include <tls-macros-x86_64.h>
#endif

#ifdef __xtensa__
#include <tls-macros-xtensa.h>
#endif

#ifdef __or1k__
#include <tls-macros-or1k.h>
#endif

#if !defined TLS_LE || !defined TLS_IE \
      || !defined TLS_LD || !defined TLS_GD
# error "No support for this architecture so far."
#endif
