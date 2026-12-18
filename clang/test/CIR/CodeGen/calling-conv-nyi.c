// RUN: not %clang_cc1 -triple x86_64-unknown-linux-gnu -fclangir -emit-cir \
// RUN:   -DSWIFTCALL %s -o %t.cir 2>&1 | FileCheck %s --check-prefix=SWIFTCALL
// RUN: not %clang_cc1 -triple i386-unknown-linux-gnu -fclangir -emit-cir \
// RUN:   -DFASTCALL %s -o %t.cir 2>&1 | FileCheck %s --check-prefix=FASTCALL
// RUN: not %clang_cc1 -triple i386-unknown-linux-gnu -fclangir -emit-cir \
// RUN:   -x c++ -DFASTCALL %s -o %t.cir 2>&1 | FileCheck %s --check-prefix=FASTCALL
// RUN: not %clang_cc1 -triple x86_64-unknown-linux-gnu -fclangir -emit-cir \
// RUN:   -x c++ -DSWIFTCALL %s -o %t.cir 2>&1 | FileCheck %s --check-prefix=SWIFTCALL
// RUN: not %clang_cc1 -triple i686-pc-windows-msvc -fclangir -emit-cir \
// RUN:   -DVECTORCALL %s -o %t.cir 2>&1 | FileCheck %s --check-prefix=VECTORCALL
// RUN: not %clang_cc1 -triple x86_64-pc-windows-msvc -fclangir -emit-llvm -DWIN_VC_CALLEE %s -o %t.ll 2>&1 \
// RUN:   | FileCheck %s --check-prefix=WITHOUT-LOWERING
// RUN: not %clang_cc1 -triple x86_64-pc-windows-msvc -fclangir -emit-llvm -DWIN_VC_CALLER %s -o %t.ll 2>&1 \
// RUN:   | FileCheck %s --check-prefix=WITHOUT-LOWERING
// RUN: not %clang_cc1 -triple x86_64-pc-windows-msvc -fclangir -emit-llvm -DWIN_VC_INDIRECT %s -o %t.ll 2>&1 \
// RUN:   | FileCheck %s --check-prefix=WITHOUT-LOWERING
// RUN: not %clang_cc1 -triple x86_64-pc-windows-msvc -fclangir -emit-llvm -DWIN_SYSV_NARROW %s -o %t.ll 2>&1 \
// RUN:   | FileCheck %s --check-prefix=WITHOUT-LOWERING
// RUN: not %clang_cc1 -triple x86_64-unknown-linux-gnu -fclangir -emit-llvm -DLINUX_MSABI_DEF %s -o %t.ll 2>&1 \
// RUN:   | FileCheck %s --check-prefix=X86-64-LOWERING
// RUN: not %clang_cc1 -triple x86_64-unknown-linux-gnu -fclangir -emit-llvm -DLINUX_MSABI_INDIRECT %s -o %t.ll 2>&1 \
// RUN:   | FileCheck %s --check-prefix=X86-64-LOWERING
// RUN: not %clang_cc1 -triple x86_64-unknown-linux-gnu -fclangir -emit-llvm -DLINUX_MSABI_VARIADIC %s -o %t.ll 2>&1 \
// RUN:   | FileCheck %s --check-prefix=X86-64-LOWERING
// RUN: not %clang_cc1 -triple x86_64-unknown-linux-gnu -fclangir -emit-llvm -DLINUX_MSABI_BOOL %s -o %t.ll 2>&1 \
// RUN:   | FileCheck %s --check-prefix=X86-64-LOWERING
// RUN: not %clang_cc1 -triple x86_64-unknown-linux-gnu -fclangir -emit-llvm -DLINUX_CAST_TO_MSABI %s -o %t.ll 2>&1 \
// RUN:   | FileCheck %s --check-prefix=CC-MISMATCH
// RUN: not %clang_cc1 -triple x86_64-unknown-linux-gnu -fclangir -emit-llvm -DLINUX_CAST_FROM_MSABI %s -o %t.ll 2>&1 \
// RUN:   | FileCheck %s --check-prefix=CC-MISMATCH
// RUN: not %clang_cc1 -triple x86_64-apple-macosx14.0 -fclangir -emit-llvm -DDARWIN_VC_NARROW_RET %s -o %t.ll 2>&1 \
// RUN:   | FileCheck %s --check-prefix=X86-64-LOWERING
// RUN: not %clang_cc1 -triple x86_64-apple-macosx14.0 -fclangir -emit-llvm -DDARWIN_VC_BITINT_RET %s -o %t.ll 2>&1 \
// RUN:   | FileCheck %s --check-prefix=X86-64-LOWERING

// Target-specific calling conventions are not representable in CIR yet. Make
// sure they are diagnosed instead of silently falling back to the C calling
// convention.

#if defined(SWIFTCALL)
#define CC __attribute__((swiftcall))
#elif defined(FASTCALL)
#define CC __attribute__((fastcall))
#elif defined(VECTORCALL)
#define CC __vectorcall
#endif

struct R {
  long long a, b, c;
};

#if defined(CC)
int CC callee(int x);

int caller(int x) { return callee(x); }
#elif defined(WIN_VC_CALLEE)
long long __vectorcall callee(struct R r) { return r.c; }
#elif defined(WIN_VC_CALLER)
long long __vectorcall callee(struct R r);
long long caller(struct R r) { return callee(r); }
#elif defined(WIN_VC_INDIRECT)
long long caller(long long (__vectorcall *fp)(struct R), struct R r) {
  return fp(r);
}
#elif defined(WIN_SYSV_NARROW)
int __attribute__((sysv_abi)) sysv_narrow(signed char a);
int call_sysv_narrow(int x) { return sysv_narrow((signed char)x); }
#elif defined(LINUX_MSABI_DEF)
long long __attribute__((ms_abi)) callee(struct R r) { return r.c; }
#elif defined(LINUX_MSABI_INDIRECT)
long long caller(long long (__attribute__((ms_abi)) *fp)(struct R),
                 struct R r) {
  return fp(r);
}
#elif defined(LINUX_MSABI_VARIADIC)
int __attribute__((ms_abi)) ms_variadic(int, ...);
int call_ms_variadic(int x) { return ms_variadic(x, x); }
#elif defined(LINUX_MSABI_BOOL)
int __attribute__((ms_abi)) ms_bool(_Bool b);
int call_ms_bool(int x) { return ms_bool(x != 0); }
#elif defined(LINUX_CAST_TO_MSABI)
long long sysv_callee(struct R r);
typedef long long (__attribute__((ms_abi)) *ms_fn)(struct R);
long long call_as_msabi(struct R *p) { return ((ms_fn)sysv_callee)(*p); }
#elif defined(LINUX_CAST_FROM_MSABI)
int __attribute__((ms_abi)) ms_callee(signed char c);
typedef int (*sysv_fn)(signed char);
int call_as_sysv(int x) { return ((sysv_fn)ms_callee)((signed char)x); }
#elif defined(DARWIN_VC_NARROW_RET)
signed char __attribute__((vectorcall)) darwin_vc_ret(int x) {
  return (signed char)x;
}
#elif defined(DARWIN_VC_BITINT_RET)
unsigned _BitInt(7) __attribute__((vectorcall)) darwin_vc_bitint(int x) {
  return x;
}
#endif

// SWIFTCALL: ClangIR code gen Not Yet Implemented: calling convention: swiftcall
// FASTCALL: ClangIR code gen Not Yet Implemented: calling convention: fastcall
// VECTORCALL: ClangIR code gen Not Yet Implemented: calling convention: vectorcall
// WITHOUT-LOWERING: calling convention not yet implemented for this signature without CallConvLowering
// X86-64-LOWERING: calling convention not yet implemented for this signature in X86_64 CallConvLowering
// CC-MISMATCH: direct call whose calling convention differs from the calling convention of its callee not yet implemented in CallConvLowering
