/* s390 (64-bit) TLS access macros.
   Based on glibc sysdeps/s390/s390-64/tls-macros.h.

   The s390 ABI uses __tls_get_offset for the general and local dynamic
   models.  It expects the GOT pointer in %r12 and the GOT offset of the
   tls_index in %r2 and returns the offset relative to the thread
   pointer in %r2.  */

#if defined PIC || defined __PIC__
# define __S390_TLS_PIC 1
#endif

#define TLS_LE(x) \
  ({ unsigned long __offset;						      \
     __asm__ ("bras %0,1f\n"						      \
	      "0:\t.quad " #x "@ntpoff\n"				      \
	      "1:\tlg %0,0(%0)"						      \
	      : "=a" (__offset) : : "cc" );				      \
     (int *) ((unsigned long) __builtin_thread_pointer () + __offset); })

#ifdef __S390_TLS_PIC
/* The linker can only relax the tls_load instruction when the GOT
   pointer is in %r12, so load it there (and restore %r12 afterwards,
   the compiler may not have set it up).  */
# define TLS_IE(x) \
  ({ unsigned long __offset, __save12;					      \
     __asm__ ("bras %0,1f\n"						      \
	      "0:\t.quad _GLOBAL_OFFSET_TABLE_-0b\n\t"			      \
	      ".quad " #x "@gotntpoff\n"				      \
	      "1:\tlgr %1,%%r12\n\t"					      \
	      "lgr %%r12,%0\n\t"					      \
	      "ag %%r12,0(%0)\n\t"					      \
	      "lg %0,8(%0)\n\t"						      \
	      "lg %0,0(%0,%%r12):tls_load:" #x "\n\t"			      \
	      "lgr %%r12,%1"						      \
	      : "=&a" (__offset), "=&a" (__save12) : : "cc" );		      \
     (int *) ((unsigned long) __builtin_thread_pointer () + __offset); })
#else
# define TLS_IE(x) \
  ({ unsigned long __offset;						      \
     __asm__ ("bras %0,1f\n"						      \
	      "0:\t.quad " #x "@indntpoff\n"				      \
	      "1:\tlg %0,0(%0)\n\t"					      \
	      "lg %0,0(%0):tls_load:" #x				      \
	      : "=&a" (__offset) : : "cc" );				      \
     (int *) ((unsigned long) __builtin_thread_pointer () + __offset); })
#endif

#ifdef __S390_TLS_PIC
# define TLS_LD(x) \
  ({ unsigned long __offset, __save12;					      \
     __asm__ ("bras %0,1f\n"						      \
	      "0:\t.quad _GLOBAL_OFFSET_TABLE_-0b\n\t"			      \
	      ".quad " #x "@tlsldm\n\t"					      \
	      ".quad " #x "@dtpoff\n"					      \
	      "1:\tlgr %1,%%r12\n\t"					      \
	      "lgr %%r12,%0\n\t"					      \
	      "ag %%r12,0(%0)\n\t"					      \
	      "lg %%r2,8(%0)\n\t"					      \
	      "brasl %%r14,__tls_get_offset@plt:tls_ldcall:" #x "\n\t"	      \
	      "lg %0,16(%0)\n\t"					      \
	      "algr %0,%%r2\n\t"					      \
	      "lgr %%r12,%1"						      \
	      : "=&a" (__offset), "=&a" (__save12)			      \
	      : : "cc", "0", "1", "2", "3", "4", "5", "14" );		      \
     (int *) ((unsigned long) __builtin_thread_pointer () + __offset); })
#else
# define TLS_LD(x) \
  ({ unsigned long __offset;						      \
     __asm__ ("bras %0,1f\n"						      \
	      "0:\t.quad " #x "@tlsldm\n\t"				      \
	      ".quad " #x "@dtpoff\n"					      \
	      "1:\tlarl %%r12,_GLOBAL_OFFSET_TABLE_\n\t"		      \
	      "lg %%r2,0(%0)\n\t"					      \
	      "brasl %%r14,__tls_get_offset@plt:tls_ldcall:" #x "\n\t"	      \
	      "lg %0,8(%0)\n\t"						      \
	      "algr %0,%%r2"						      \
	      : "=&a" (__offset)					      \
	      : : "cc", "0", "1", "2", "3", "4", "5", "12", "14" );	      \
     (int *) ((unsigned long) __builtin_thread_pointer () + __offset); })
#endif

#ifdef __S390_TLS_PIC
# define TLS_GD(x) \
  ({ unsigned long __offset, __save12;					      \
     __asm__ ("bras %0,1f\n"						      \
	      "0:\t.quad _GLOBAL_OFFSET_TABLE_-0b\n\t"			      \
	      ".quad " #x "@tlsgd\n"					      \
	      "1:\tlgr %1,%%r12\n\t"					      \
	      "lgr %%r12,%0\n\t"					      \
	      "ag %%r12,0(%0)\n\t"					      \
	      "lg %%r2,8(%0)\n\t"					      \
	      "brasl %%r14,__tls_get_offset@plt:tls_gdcall:" #x "\n\t"	      \
	      "lgr %0,%%r2\n\t"						      \
	      "lgr %%r12,%1"						      \
	      : "=&a" (__offset), "=&a" (__save12)			      \
	      : : "cc", "0", "1", "2", "3", "4", "5", "14" );		      \
     (int *) ((unsigned long) __builtin_thread_pointer () + __offset); })
#else
# define TLS_GD(x) \
  ({ unsigned long __offset;						      \
     __asm__ ("bras %0,1f\n"						      \
	      "0:\t.quad " #x "@tlsgd\n"				      \
	      "1:\tlarl %%r12,_GLOBAL_OFFSET_TABLE_\n\t"		      \
	      "lg %%r2,0(%0)\n\t"					      \
	      "brasl %%r14,__tls_get_offset@plt:tls_gdcall:" #x "\n\t"	      \
	      "lgr %0,%%r2"						      \
	      : "=&a" (__offset)					      \
	      : : "cc", "0", "1", "2", "3", "4", "5", "12", "14" );	      \
     (int *) ((unsigned long) __builtin_thread_pointer () + __offset); })
#endif
