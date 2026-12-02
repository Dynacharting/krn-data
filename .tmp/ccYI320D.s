	.file	"exec.cc"
	.text
.Ltext0:
	.file 0 "/home/ndrandal/encultured-workspace/trees/chart-fill-history-regions-computed-by-k/ENC-1897-krn-data/build/_deps/arrow-build/src/arrow" "/home/ndrandal/encultured-workspace/trees/chart-fill-history-regions-computed-by-k/ENC-1897-krn-data/build/_deps/arrow-src/cpp/src/arrow/compute/exec.cc"
	.section	.text._ZNSt9exceptionC2Ev,"axG",@progbits,_ZNSt9exceptionC5Ev,comdat
	.align 2
	.weak	_ZNSt9exceptionC2Ev
	.type	_ZNSt9exceptionC2Ev, @function
_ZNSt9exceptionC2Ev:
.LFB3:
	.file 1 "/usr/include/c++/16/bits/exception.h"
	.loc 1 64 26
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
.LBB3729:
	.loc 1 64 55
	movq	_ZTVSt9exception@GOTPCREL(%rip), %rax
	leaq	16(%rax), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, (%rax)
.LBE3729:
	.loc 1 64 57
	nop
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE3:
	.size	_ZNSt9exceptionC2Ev, .-_ZNSt9exceptionC2Ev
	.weak	_ZNSt9exceptionC1Ev
	.set	_ZNSt9exceptionC1Ev,_ZNSt9exceptionC2Ev
	.section	.text._ZnwmPv,"axG",@progbits,_ZnwmPv,comdat
	.weak	_ZnwmPv
	.type	_ZnwmPv, @function
_ZnwmPv:
.LFB11:
	.file 2 "/usr/include/c++/16/new"
	.loc 2 170 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	.loc 2 170 10
	movq	-16(%rbp), %rax
	.loc 2 170 15
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE11:
	.size	_ZnwmPv, .-_ZnwmPv
	.section	.text._ZdlPvS_,"axG",@progbits,_ZdlPvS_,comdat
	.weak	_ZdlPvS_
	.type	_ZdlPvS_, @function
_ZdlPvS_:
.LFB13:
	.loc 2 179 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	.loc 2 179 3
	nop
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE13:
	.size	_ZdlPvS_, .-_ZdlPvS_
	.section	.text._ZStanSt12memory_orderSt23__memory_order_modifier,"axG",@progbits,_ZStanSt12memory_orderSt23__memory_order_modifier,comdat
	.weak	_ZStanSt12memory_orderSt23__memory_order_modifier
	.type	_ZStanSt12memory_orderSt23__memory_order_modifier, @function
_ZStanSt12memory_orderSt23__memory_order_modifier:
.LFB235:
	.file 3 "/usr/include/c++/16/bits/atomic_base.h"
	.loc 3 111 3
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movl	%edi, -4(%rbp)
	movl	%esi, -8(%rbp)
	.loc 3 112 36
	movl	-8(%rbp), %eax
	.loc 3 112 46
	andl	-4(%rbp), %eax
	.loc 3 113 3
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE235:
	.size	_ZStanSt12memory_orderSt23__memory_order_modifier, .-_ZStanSt12memory_orderSt23__memory_order_modifier
	.section	.text._ZNSt6atomicIlEC2El,"axG",@progbits,_ZNSt6atomicIlEC5El,comdat
	.align 2
	.weak	_ZNSt6atomicIlEC2El
	.type	_ZNSt6atomicIlEC2El, @function
_ZNSt6atomicIlEC2El:
.LFB564:
	.file 4 "/usr/include/c++/16/atomic"
	.loc 4 921 17
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
.LBB3730:
	.loc 4 921 71
	movq	-8(%rbp), %rax
	movq	-16(%rbp), %rdx
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt13__atomic_baseIlEC2El@PLT
.LBE3730:
	.loc 4 921 75 discriminator 1
	nop
	.loc 4 921 75 is_stmt 0
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE564:
	.size	_ZNSt6atomicIlEC2El, .-_ZNSt6atomicIlEC2El
	.weak	_ZNSt6atomicIlEC1El
	.set	_ZNSt6atomicIlEC1El,_ZNSt6atomicIlEC2El
	.section	.text._ZNSt14numeric_limitsIlE3maxEv,"axG",@progbits,_ZNSt14numeric_limitsIlE3maxEv,comdat
	.weak	_ZNSt14numeric_limitsIlE3maxEv
	.type	_ZNSt14numeric_limitsIlE3maxEv, @function
_ZNSt14numeric_limitsIlE3maxEv:
.LFB780:
	.file 5 "/usr/include/c++/16/limits"
	.loc 5 1214 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	.loc 5 1214 44
	movabsq	$9223372036854775807, %rax
	.loc 5 1214 58
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE780:
	.size	_ZNSt14numeric_limitsIlE3maxEv, .-_ZNSt14numeric_limitsIlE3maxEv
	.weak	_ZNSt6ranges4_Cpo9iter_moveE
	.section	.rodata._ZNSt6ranges4_Cpo9iter_moveE,"aG",@progbits,_ZNSt6ranges4_Cpo9iter_moveE,comdat
	.type	_ZNSt6ranges4_Cpo9iter_moveE, @gnu_unique_object
	.size	_ZNSt6ranges4_Cpo9iter_moveE, 1
_ZNSt6ranges4_Cpo9iter_moveE:
	.zero	1
	.section	.text._ZNKSt9type_info4nameEv,"axG",@progbits,_ZNKSt9type_info4nameEv,comdat
	.align 2
	.weak	_ZNKSt9type_info4nameEv
	.type	_ZNKSt9type_info4nameEv, @function
_ZNKSt9type_info4nameEv:
.LFB1886:
	.file 6 "/usr/include/c++/16/typeinfo"
	.loc 6 104 17
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	.loc 6 105 14
	movq	-8(%rbp), %rax
	movq	8(%rax), %rax
	.loc 6 105 22
	movzbl	(%rax), %eax
	.loc 6 105 31
	cmpb	$42, %al
	jne	.L11
	.loc 6 105 33 discriminator 1
	movq	-8(%rbp), %rax
	movq	8(%rax), %rax
	.loc 6 105 46 discriminator 1
	addq	$1, %rax
	.loc 6 105 46 is_stmt 0 discriminator 3
	jmp	.L13
.L11:
	.loc 6 105 46 discriminator 2
	movq	-8(%rbp), %rax
	movq	8(%rax), %rax
.L13:
	.loc 6 105 54 is_stmt 1
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE1886:
	.size	_ZNKSt9type_info4nameEv, .-_ZNKSt9type_info4nameEv
	.section	.text._ZNKSt9type_infoeqERKS_,"axG",@progbits,_ZNKSt9type_infoeqERKS_,comdat
	.align 2
	.weak	_ZNKSt9type_infoeqERKS_
	.type	_ZNKSt9type_infoeqERKS_, @function
_ZNKSt9type_infoeqERKS_:
.LFB1892:
	.loc 6 198 3
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	.loc 6 202 9
	movq	-8(%rbp), %rax
	movq	8(%rax), %rdx
	.loc 6 202 25
	movq	-16(%rbp), %rax
	movq	8(%rax), %rax
	.loc 6 202 5
	cmpq	%rax, %rdx
	jne	.L15
	.loc 6 203 14
	movl	$1, %eax
	jmp	.L16
.L15:
	.loc 6 210 12
	movq	-8(%rbp), %rax
	movq	8(%rax), %rax
	.loc 6 210 20
	movzbl	(%rax), %eax
	.loc 6 210 29
	cmpb	$42, %al
	je	.L17
	.loc 6 210 49 discriminator 1
	movq	-16(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNKSt9type_info4nameEv@PLT
	movq	%rax, %rdx
	.loc 6 210 50 discriminator 2
	movq	-8(%rbp), %rax
	movq	8(%rax), %rax
	.loc 6 210 49 discriminator 2
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	strcmp@PLT
	.loc 6 210 29 discriminator 3
	testl	%eax, %eax
	jne	.L17
	.loc 6 210 29 is_stmt 0 discriminator 4
	movl	$1, %eax
	.loc 6 210 75 is_stmt 1 discriminator 6
	jmp	.L19
.L17:
	.loc 6 210 29 discriminator 5
	movl	$0, %eax
.L19:
	.loc 6 210 75 discriminator 6
	nop
.L16:
	.loc 6 214 3
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE1892:
	.size	_ZNKSt9type_infoeqERKS_, .-_ZNKSt9type_infoeqERKS_
	.section	.text._ZNSt11char_traitsIcE6assignERcRKc,"axG",@progbits,_ZNSt11char_traitsIcE6assignERcRKc,comdat
	.weak	_ZNSt11char_traitsIcE6assignERcRKc
	.type	_ZNSt11char_traitsIcE6assignERcRKc, @function
_ZNSt11char_traitsIcE6assignERcRKc:
.LFB1944:
	.file 7 "/usr/include/c++/16/bits/char_traits.h"
	.loc 7 348 7
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	.loc 7 355 9
	movq	-16(%rbp), %rax
	movzbl	(%rax), %edx
	.loc 7 355 7
	movq	-8(%rbp), %rax
	movb	%dl, (%rax)
	.loc 7 356 7
	nop
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE1944:
	.size	_ZNSt11char_traitsIcE6assignERcRKc, .-_ZNSt11char_traitsIcE6assignERcRKc
	.section	.text._ZNSt11char_traitsIcE6lengthEPKc,"axG",@progbits,_ZNSt11char_traitsIcE6lengthEPKc,comdat
	.weak	_ZNSt11char_traitsIcE6lengthEPKc
	.type	_ZNSt11char_traitsIcE6lengthEPKc, @function
_ZNSt11char_traitsIcE6lengthEPKc:
.LFB1948:
	.loc 7 390 7
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 7 396 25
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	strlen@PLT
	.loc 7 396 29 discriminator 1
	nop
	.loc 7 397 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE1948:
	.size	_ZNSt11char_traitsIcE6lengthEPKc, .-_ZNSt11char_traitsIcE6lengthEPKc
	.section	.text._ZNSt11char_traitsIcE4moveEPcPKcm,"axG",@progbits,_ZNSt11char_traitsIcE4moveEPcPKcm,comdat
	.weak	_ZNSt11char_traitsIcE4moveEPcPKcm
	.type	_ZNSt11char_traitsIcE4moveEPcPKcm, @function
_ZNSt11char_traitsIcE4moveEPcPKcm:
.LFB1950:
	.loc 7 412 7
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$32, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	movq	%rdx, -24(%rbp)
	.loc 7 414 2
	cmpq	$0, -24(%rbp)
	jne	.L24
	.loc 7 415 11
	movq	-8(%rbp), %rax
	jmp	.L25
.L24:
	.loc 7 420 50
	movq	-24(%rbp), %rdx
	movq	-16(%rbp), %rcx
	movq	-8(%rbp), %rax
	movq	%rcx, %rsi
	movq	%rax, %rdi
	call	memmove@PLT
	.loc 7 420 67 discriminator 1
	nop
.L25:
	.loc 7 421 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE1950:
	.size	_ZNSt11char_traitsIcE4moveEPcPKcm, .-_ZNSt11char_traitsIcE4moveEPcPKcm
	.section	.text._ZNSt11char_traitsIcE4copyEPcPKcm,"axG",@progbits,_ZNSt11char_traitsIcE4copyEPcPKcm,comdat
	.weak	_ZNSt11char_traitsIcE4copyEPcPKcm
	.type	_ZNSt11char_traitsIcE4copyEPcPKcm, @function
_ZNSt11char_traitsIcE4copyEPcPKcm:
.LFB1951:
	.loc 7 424 7
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$32, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	movq	%rdx, -24(%rbp)
	.loc 7 426 2
	cmpq	$0, -24(%rbp)
	jne	.L27
	.loc 7 427 11
	movq	-8(%rbp), %rax
	jmp	.L28
.L27:
	.loc 7 432 49
	movq	-8(%rbp), %rdx
	movq	-16(%rbp), %rax
	movq	%rdx, %rcx
	movq	%rax, %rsi
	movq	-24(%rbp), %rax
	movq	%rax, %rdx
	movq	%rcx, %rdi
	call	memcpy@PLT
	.loc 7 432 66 discriminator 1
	nop
.L28:
	.loc 7 433 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE1951:
	.size	_ZNSt11char_traitsIcE4copyEPcPKcm, .-_ZNSt11char_traitsIcE4copyEPcPKcm
	.section	.text._ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE12_Alloc_hiderD2Ev,"axG",@progbits,_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE12_Alloc_hiderD5Ev,comdat
	.align 2
	.weak	_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE12_Alloc_hiderD2Ev
	.type	_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE12_Alloc_hiderD2Ev, @function
_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE12_Alloc_hiderD2Ev:
.LFB2373:
	.file 8 "/usr/include/c++/16/bits/basic_string.h"
	.loc 8 196 14
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -24(%rbp)
	movq	-24(%rbp), %rax
	movq	%rax, -8(%rbp)
.LBB3731:
.LBB3732:
.LBB3733:
	.file 9 "/usr/include/c++/16/bits/allocator.h"
	.loc 9 189 39
	nop
.LBE3733:
.LBE3732:
.LBE3731:
	.loc 8 196 14 discriminator 1
	nop
	.loc 8 196 14 is_stmt 0
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE2373:
	.size	_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE12_Alloc_hiderD2Ev, .-_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE12_Alloc_hiderD2Ev
	.weak	_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE12_Alloc_hiderD1Ev
	.set	_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE12_Alloc_hiderD1Ev,_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE12_Alloc_hiderD2Ev
	.section	.text._ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE13_M_local_dataEv,"axG",@progbits,_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE13_M_local_dataEv,comdat
	.align 2
	.weak	_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE13_M_local_dataEv
	.type	_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE13_M_local_dataEv, @function
_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE13_M_local_dataEv:
.LFB2377:
	.loc 8 242 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 8 245 51
	movq	-8(%rbp), %rax
	addq	$16, %rax
	.loc 8 245 49
	movq	%rax, %rdi
	call	_ZNSt19__ptr_traits_ptr_toIPccLb0EE10pointer_toERc@PLT
	.loc 8 249 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE2377:
	.size	_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE13_M_local_dataEv, .-_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE13_M_local_dataEv
	.section	.text._ZNSt19__ptr_traits_ptr_toIPccLb0EE10pointer_toERc,"axG",@progbits,_ZNSt19__ptr_traits_ptr_toIPccLb0EE10pointer_toERc,comdat
	.weak	_ZNSt19__ptr_traits_ptr_toIPccLb0EE10pointer_toERc
	.type	_ZNSt19__ptr_traits_ptr_toIPccLb0EE10pointer_toERc, @function
_ZNSt19__ptr_traits_ptr_toIPccLb0EE10pointer_toERc:
.LFB2378:
	.file 10 "/usr/include/c++/16/bits/ptr_traits.h"
	.loc 10 134 7
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -24(%rbp)
	movq	-24(%rbp), %rax
	movq	%rax, -8(%rbp)
.LBB3734:
.LBB3735:
	.file 11 "/usr/include/c++/16/bits/move.h"
	.loc 11 177 37
	movq	-8(%rbp), %rax
.LBE3735:
.LBE3734:
	.loc 10 135 37
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE2378:
	.size	_ZNSt19__ptr_traits_ptr_toIPccLb0EE10pointer_toERc, .-_ZNSt19__ptr_traits_ptr_toIPccLb0EE10pointer_toERc
	.section	.text._ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE12_Alloc_hiderC2EPcOS3_,"axG",@progbits,_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE12_Alloc_hiderC5EPcOS3_,comdat
	.align 2
	.weak	_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE12_Alloc_hiderC2EPcOS3_
	.type	_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE12_Alloc_hiderC2EPcOS3_, @function
_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE12_Alloc_hiderC2EPcOS3_:
.LFB2387:
	.loc 8 207 2
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -56(%rbp)
	movq	%rsi, -64(%rbp)
	movq	%rdx, -72(%rbp)
	movq	-72(%rbp), %rax
	movq	%rax, -40(%rbp)
.LBB3736:
.LBB3737:
.LBB3738:
	.loc 11 139 74
	movq	-40(%rbp), %rax
	movq	-56(%rbp), %rdx
	movq	%rdx, -8(%rbp)
	movq	%rax, -16(%rbp)
	movq	-8(%rbp), %rax
	movq	%rax, -24(%rbp)
	movq	-16(%rbp), %rax
	movq	%rax, -32(%rbp)
.LBE3738:
.LBE3737:
.LBB3739:
.LBB3740:
.LBB3741:
.LBB3742:
.LBB3743:
	.file 12 "/usr/include/c++/16/bits/new_allocator.h"
	.loc 12 92 71
	nop
.LBE3743:
.LBE3742:
.LBE3741:
	.loc 9 173 38 discriminator 1
	nop
.LBE3740:
.LBE3739:
	.loc 8 208 36 discriminator 2
	movq	-56(%rbp), %rax
	movq	-64(%rbp), %rdx
	movq	%rdx, (%rax)
.LBE3736:
	.loc 8 208 50 discriminator 2
	nop
	.loc 8 208 50 is_stmt 0
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE2387:
	.size	_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE12_Alloc_hiderC2EPcOS3_, .-_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE12_Alloc_hiderC2EPcOS3_
	.weak	_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE12_Alloc_hiderC1EPcOS3_
	.set	_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE12_Alloc_hiderC1EPcOS3_,_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEE12_Alloc_hiderC2EPcOS3_
	.section	.text._ZSt3minIlERKT_S2_S2_,"axG",@progbits,_ZSt3minIlERKT_S2_S2_,comdat
	.weak	_ZSt3minIlERKT_S2_S2_
	.type	_ZSt3minIlERKT_S2_S2_, @function
_ZSt3minIlERKT_S2_S2_:
.LFB2773:
	.file 13 "/usr/include/c++/16/bits/stl_algobase.h"
	.loc 13 232 5 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	.loc 13 237 15
	movq	-16(%rbp), %rax
	movq	(%rax), %rdx
	movq	-8(%rbp), %rax
	movq	(%rax), %rax
	.loc 13 237 7
	cmpq	%rax, %rdx
	jge	.L38
	.loc 13 238 9
	movq	-16(%rbp), %rax
	jmp	.L39
.L38:
	.loc 13 239 14
	movq	-8(%rbp), %rax
.L39:
	.loc 13 240 5
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE2773:
	.size	_ZSt3minIlERKT_S2_S2_, .-_ZSt3minIlERKT_S2_S2_
	.section	.text._ZNSt12bad_weak_ptrC2Ev,"axG",@progbits,_ZNSt12bad_weak_ptrC5Ev,comdat
	.align 2
	.weak	_ZNSt12bad_weak_ptrC2Ev
	.type	_ZNSt12bad_weak_ptrC2Ev, @function
_ZNSt12bad_weak_ptrC2Ev:
.LFB3176:
	.file 14 "/usr/include/c++/16/bits/shared_ptr_base.h"
	.loc 14 84 9
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3744:
	.loc 14 84 9
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt9exceptionC2Ev@PLT
	.loc 14 84 9 is_stmt 0 discriminator 1
	movq	_ZTVSt12bad_weak_ptr@GOTPCREL(%rip), %rax
	leaq	16(%rax), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, (%rax)
.LBE3744:
	nop
	.loc 14 84 9
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE3176:
	.size	_ZNSt12bad_weak_ptrC2Ev, .-_ZNSt12bad_weak_ptrC2Ev
	.weak	_ZNSt12bad_weak_ptrC1Ev
	.set	_ZNSt12bad_weak_ptrC1Ev,_ZNSt12bad_weak_ptrC2Ev
	.section	.text._ZSt20__throw_bad_weak_ptrv,"axG",@progbits,_ZSt20__throw_bad_weak_ptrv,comdat
	.weak	_ZSt20__throw_bad_weak_ptrv
	.type	_ZSt20__throw_bad_weak_ptrv, @function
_ZSt20__throw_bad_weak_ptrv:
.LFB3174:
	.loc 14 95 3 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	pushq	%rbx
	subq	$8, %rsp
	.cfi_offset 3, -24
	.loc 14 95 5
	movl	$8, %edi
	call	__cxa_allocate_exception@PLT
	movq	%rax, %rbx
	.loc 14 95 5 is_stmt 0 discriminator 1
	movq	$0, (%rbx)
	movq	%rbx, %rdi
	call	_ZNSt12bad_weak_ptrC1Ev@PLT
	.loc 14 95 5 discriminator 2
	movq	_ZNSt12bad_weak_ptrD1Ev@GOTPCREL(%rip), %rax
	movq	%rax, %rdx
	movq	_ZTISt12bad_weak_ptr@GOTPCREL(%rip), %rax
	movq	%rax, %rsi
	movq	%rbx, %rdi
	call	__cxa_throw@PLT
	.cfi_endproc
.LFE3174:
	.size	_ZSt20__throw_bad_weak_ptrv, .-_ZSt20__throw_bad_weak_ptrv
	.section	.text._ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE23_M_add_ref_lock_nothrowEv,"axG",@progbits,_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE23_M_add_ref_lock_nothrowEv,comdat
	.align 2
	.weak	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE23_M_add_ref_lock_nothrowEv
	.type	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE23_M_add_ref_lock_nothrowEv, @function
_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE23_M_add_ref_lock_nothrowEv:
.LFB3194:
	.loc 14 350 5 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$32, %rsp
	movq	%rdi, -24(%rbp)
	.loc 14 352 46
	movq	-24(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNKSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE16_M_get_use_countEv@PLT
	.loc 14 352 47 discriminator 1
	movl	%eax, -4(%rbp)
.L46:
	.loc 14 355 16
	movl	-4(%rbp), %eax
	.loc 14 355 4
	testl	%eax, %eax
	jne	.L43
	.loc 14 356 13
	movl	$0, %eax
	jmp	.L47
.L43:
	.loc 14 360 76
	movl	-4(%rbp), %eax
	addl	$1, %eax
	.loc 14 360 42
	movl	%eax, %ecx
	.loc 14 360 43
	movq	-24(%rbp), %rax
	leaq	8(%rax), %rsi
	.loc 14 360 42
	leaq	-4(%rbp), %rdx
	movl	(%rdx), %eax
	lock cmpxchgl	%ecx, (%rsi)
	movl	%eax, %ecx
	sete	%al
	testb	%al, %al
	jne	.L45
	movl	%ecx, (%rdx)
.L45:
	.loc 14 360 14 discriminator 1
	xorl	$1, %eax
	testb	%al, %al
	jne	.L46
	.loc 14 363 13
	movl	-4(%rbp), %eax
	movl	%eax, %edi
	call	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE6_S_chkEi@PLT
	.loc 14 364 14
	movl	$1, %eax
.L47:
	.loc 14 365 5
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE3194:
	.size	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE23_M_add_ref_lock_nothrowEv, .-_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE23_M_add_ref_lock_nothrowEv
	.section	.text._ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE10_M_releaseEv,"axG",@progbits,_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE10_M_releaseEv,comdat
	.align 2
	.weak	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE10_M_releaseEv
	.type	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE10_M_releaseEv, @function
_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE10_M_releaseEv:
.LFB3197:
	.loc 14 393 5
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$112, %rsp
	movq	%rdi, -104(%rbp)
	.loc 14 398 22
	movb	$1, -1(%rbp)
	.loc 14 401 22
	movb	$1, -2(%rbp)
	.loc 14 405 22
	movb	$1, -3(%rbp)
.LBB3745:
.LBB3746:
	.loc 14 408 18
	movl	$32, -8(%rbp)
	.loc 14 409 18
	movl	$32, -12(%rbp)
	.loc 14 410 24
	movabsq	$4294967297, %rax
	movq	%rax, -24(%rbp)
	.loc 14 411 9
	movq	-104(%rbp), %rax
	addq	$8, %rax
	movq	%rax, -32(%rbp)
	.loc 14 414 23
	movq	-32(%rbp), %rax
	movq	(%rax), %rdx
	.loc 14 414 57 discriminator 1
	movabsq	$4294967297, %rax
	cmpq	%rax, %rdx
	sete	%al
	.loc 14 414 4 discriminator 1
	testb	%al, %al
	je	.L49
	.loc 14 420 37
	movq	-104(%rbp), %rax
	movl	$0, 8(%rax)
	.loc 14 420 24
	movq	-104(%rbp), %rax
	movl	8(%rax), %edx
	.loc 14 420 22
	movq	-104(%rbp), %rax
	movl	%edx, 12(%rax)
	.loc 14 423 18
	movq	-104(%rbp), %rax
	movq	(%rax), %rax
	addq	$16, %rax
	movq	(%rax), %rdx
	movq	-104(%rbp), %rax
	movq	%rax, %rdi
	call	*%rdx
.LVL0:
	.loc 14 424 18
	movq	-104(%rbp), %rax
	movq	(%rax), %rax
	addq	$24, %rax
	movq	(%rax), %rdx
	movq	-104(%rbp), %rax
	movq	%rax, %rdi
	call	*%rdx
.LVL1:
	.loc 14 425 8
	jmp	.L48
.L49:
	.loc 14 427 46
	movq	-104(%rbp), %rax
	addq	$8, %rax
	movq	%rax, -40(%rbp)
	movl	$-1, -44(%rbp)
.LBB3747:
.LBB3748:
.LBB3749:
.LBB3750:
	.file 15 "/usr/include/c++/16/ext/atomicity.h"
	.loc 15 57 14
	movq	__libc_single_threaded@GOTPCREL(%rip), %rax
	movzbl	(%rax), %eax
	testb	%al, %al
	setne	%al
.LBE3750:
.LBE3749:
	.loc 15 141 5 discriminator 1
	testb	%al, %al
	je	.L52
	movq	-40(%rbp), %rax
	movq	%rax, -56(%rbp)
	movl	-44(%rbp), %eax
	movl	%eax, -60(%rbp)
.LBB3751:
.LBB3752:
	.loc 15 116 18
	movq	-56(%rbp), %rax
	movl	(%rax), %eax
	movl	%eax, -64(%rbp)
	.loc 15 119 9
	movl	-64(%rbp), %eax
	movl	%eax, -68(%rbp)
	.loc 15 120 12
	movl	-60(%rbp), %eax
	.loc 15 120 9
	addl	%eax, -68(%rbp)
	.loc 15 121 14
	movl	-68(%rbp), %edx
	.loc 15 121 12
	movq	-56(%rbp), %rax
	movl	%edx, (%rax)
	.loc 15 122 12
	movl	-64(%rbp), %eax
.LBE3752:
.LBE3751:
	.loc 15 142 52 discriminator 1
	jmp	.L54
.L52:
	movq	-40(%rbp), %rax
	movq	%rax, -80(%rbp)
	movl	-44(%rbp), %eax
	movl	%eax, -84(%rbp)
.LBB3753:
.LBB3754:
	.loc 15 71 30
	movl	-84(%rbp), %edx
	movq	-80(%rbp), %rax
	lock xaddl	%edx, (%rax)
	.loc 15 71 61 discriminator 1
	movl	%edx, %eax
.LBE3754:
.LBE3753:
	.loc 15 144 45 discriminator 1
	nop
.L54:
.LBE3748:
.LBE3747:
	.loc 14 427 66 discriminator 1
	cmpl	$1, %eax
	sete	%al
	.loc 14 427 4 discriminator 1
	testb	%al, %al
	je	.L48
	.loc 14 430 32
	movq	-104(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE24_M_release_last_use_coldEv@PLT
	.loc 14 431 8
	nop
.L48:
.LBE3746:
.LBE3745:
	.loc 14 441 5
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE3197:
	.size	_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE10_M_releaseEv, .-_ZNSt16_Sp_counted_baseILN9__gnu_cxx12_Lock_policyE2EE10_M_releaseEv
	.weak	_ZZNSt19_Sp_make_shared_tag5_S_tiEvE5__tag
	.section	.rodata._ZZNSt19_Sp_make_shared_tag5_S_tiEvE5__tag,"aG",@progbits,_ZZNSt19_Sp_make_shared_tag5_S_tiEvE5__tag,comdat
	.align 8
	.type	_ZZNSt19_Sp_make_shared_tag5_S_tiEvE5__tag, @gnu_unique_object
	.size	_ZZNSt19_Sp_make_shared_tag5_S_tiEvE5__tag, 16
_ZZNSt19_Sp_make_shared_tag5_S_tiEvE5__tag:
	.zero	16
	.section	.text._ZNSt19_Sp_make_shared_tag5_S_tiEv,"axG",@progbits,_ZNSt19_Sp_make_shared_tag5_S_tiEv,comdat
	.weak	_ZNSt19_Sp_make_shared_tag5_S_tiEv
	.type	_ZNSt19_Sp_make_shared_tag5_S_tiEv, @function
_ZNSt19_Sp_make_shared_tag5_S_tiEv:
.LFB3220:
	.loc 14 631 5
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	.loc 14 634 54
	movq	_ZZNSt19_Sp_make_shared_tag5_S_tiEvE5__tag@GOTPCREL(%rip), %rax
	.loc 14 635 5
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE3220:
	.size	_ZNSt19_Sp_make_shared_tag5_S_tiEv, .-_ZNSt19_Sp_make_shared_tag5_S_tiEv
	.section	.text._ZNKSt18bad_variant_access4whatEv,"axG",@progbits,_ZNKSt18bad_variant_access4whatEv,comdat
	.align 2
	.weak	_ZNKSt18bad_variant_access4whatEv
	.type	_ZNKSt18bad_variant_access4whatEv, @function
_ZNKSt18bad_variant_access4whatEv:
.LFB4117:
	.file 16 "/usr/include/c++/16/variant"
	.loc 16 1426 55
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	.loc 16 1428 14
	movq	-8(%rbp), %rax
	movq	8(%rax), %rax
	.loc 16 1428 25
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4117:
	.size	_ZNKSt18bad_variant_access4whatEv, .-_ZNKSt18bad_variant_access4whatEv
	.section	.text._ZNSt18bad_variant_accessC2EPKc,"axG",@progbits,_ZNSt18bad_variant_accessC5EPKc,comdat
	.align 2
	.weak	_ZNSt18bad_variant_accessC2EPKc
	.type	_ZNSt18bad_variant_accessC2EPKc, @function
_ZNSt18bad_variant_accessC2EPKc:
.LFB4119:
	.loc 16 1433 5
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
.LBB3755:
	.loc 16 1433 75
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt9exceptionC2Ev@PLT
	.loc 16 1433 75 is_stmt 0 discriminator 1
	movq	_ZTVSt18bad_variant_access@GOTPCREL(%rip), %rax
	leaq	16(%rax), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, (%rax)
	.loc 16 1433 57 is_stmt 1 discriminator 1
	movq	-8(%rbp), %rax
	movq	-16(%rbp), %rdx
	movq	%rdx, 8(%rax)
.LBE3755:
	.loc 16 1433 79 discriminator 1
	nop
	.loc 16 1433 79 is_stmt 0
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4119:
	.size	_ZNSt18bad_variant_accessC2EPKc, .-_ZNSt18bad_variant_accessC2EPKc
	.weak	_ZNSt18bad_variant_accessC1EPKc
	.set	_ZNSt18bad_variant_accessC1EPKc,_ZNSt18bad_variant_accessC2EPKc
	.weak	_ZZSt26__throw_bad_variant_accessjE9__reasons
	.section	.rodata
	.align 8
.LC0:
	.string	"std::get: wrong index for variant"
	.align 8
.LC1:
	.string	"std::get: variant is valueless"
	.align 8
.LC2:
	.string	"std::visit: variant is valueless"
	.align 8
.LC3:
	.string	"std::visit<R>: variant is valueless"
	.section	.data.rel.ro.local._ZZSt26__throw_bad_variant_accessjE9__reasons,"awG",@progbits,_ZZSt26__throw_bad_variant_accessjE9__reasons,comdat
	.align 32
	.type	_ZZSt26__throw_bad_variant_accessjE9__reasons, @gnu_unique_object
	.size	_ZZSt26__throw_bad_variant_accessjE9__reasons, 32
_ZZSt26__throw_bad_variant_accessjE9__reasons:
	.quad	.LC0
	.quad	.LC1
	.quad	.LC2
	.quad	.LC3
	.section	.text._ZNSt18bad_variant_accessD2Ev,"axG",@progbits,_ZNSt18bad_variant_accessD5Ev,comdat
	.align 2
	.weak	_ZNSt18bad_variant_accessD2Ev
	.type	_ZNSt18bad_variant_accessD2Ev, @function
_ZNSt18bad_variant_accessD2Ev:
.LFB4123:
	.loc 16 1421 9 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3756:
	.loc 16 1421 9
	movq	_ZTVSt18bad_variant_access@GOTPCREL(%rip), %rax
	leaq	16(%rax), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, (%rax)
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt9exceptionD2Ev@PLT
.LBE3756:
	.loc 16 1421 9 is_stmt 0 discriminator 1
	nop
	.loc 16 1421 9
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4123:
	.size	_ZNSt18bad_variant_accessD2Ev, .-_ZNSt18bad_variant_accessD2Ev
	.weak	_ZNSt18bad_variant_accessD1Ev
	.set	_ZNSt18bad_variant_accessD1Ev,_ZNSt18bad_variant_accessD2Ev
	.section	.text._ZNSt18bad_variant_accessD0Ev,"axG",@progbits,_ZNSt18bad_variant_accessD5Ev,comdat
	.align 2
	.weak	_ZNSt18bad_variant_accessD0Ev
	.type	_ZNSt18bad_variant_accessD0Ev, @function
_ZNSt18bad_variant_accessD0Ev:
.LFB4125:
	.loc 16 1421 9 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 16 1421 9
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt18bad_variant_accessD1Ev@PLT
	.loc 16 1421 9 is_stmt 0 discriminator 1
	movq	-8(%rbp), %rax
	movl	$16, %esi
	movq	%rax, %rdi
	call	_ZdlPvm@PLT
	.loc 16 1421 9
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4125:
	.size	_ZNSt18bad_variant_accessD0Ev, .-_ZNSt18bad_variant_accessD0Ev
	.section	.text._ZSt26__throw_bad_variant_accessj,"axG",@progbits,_ZSt26__throw_bad_variant_accessj,comdat
	.weak	_ZSt26__throw_bad_variant_accessj
	.type	_ZSt26__throw_bad_variant_accessj, @function
_ZSt26__throw_bad_variant_accessj:
.LFB4121:
	.loc 16 1439 5 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	pushq	%rbx
	subq	$24, %rsp
	.cfi_offset 3, -24
	movl	%edi, -20(%rbp)
	.loc 16 1447 7
	movl	$16, %edi
	call	__cxa_allocate_exception@PLT
	movq	%rax, %rbx
	.loc 16 1447 7 is_stmt 0 discriminator 1
	movl	-20(%rbp), %eax
	andl	$3, %eax
	movl	%eax, %edx
	movq	_ZZSt26__throw_bad_variant_accessjE9__reasons@GOTPCREL(%rip), %rax
	movl	%edx, %edx
	movq	(%rax,%rdx,8), %rax
	movq	%rax, %rsi
	movq	%rbx, %rdi
	call	_ZNSt18bad_variant_accessC1EPKc@PLT
	.loc 16 1447 7 discriminator 2
	movq	_ZNSt18bad_variant_accessD1Ev@GOTPCREL(%rip), %rax
	movq	%rax, %rdx
	movq	_ZTISt18bad_variant_access@GOTPCREL(%rip), %rax
	movq	%rax, %rsi
	movq	%rbx, %rdi
	call	__cxa_throw@PLT
	.cfi_endproc
.LFE4121:
	.size	_ZSt26__throw_bad_variant_accessj, .-_ZSt26__throw_bad_variant_accessj
	.section	.rodata
	.align 8
	.type	_ZN5arrowL25kDefaultAbsoluteToleranceE, @object
	.size	_ZN5arrowL25kDefaultAbsoluteToleranceE, 8
_ZN5arrowL25kDefaultAbsoluteToleranceE:
	.long	-1998362383
	.long	1055193269
	.section	.text._ZN5arrow8internal19StringStreamWrapper6streamEv,"axG",@progbits,_ZN5arrow8internal19StringStreamWrapper6streamEv,comdat
	.align 2
	.weak	_ZN5arrow8internal19StringStreamWrapper6streamEv
	.type	_ZN5arrow8internal19StringStreamWrapper6streamEv, @function
_ZN5arrow8internal19StringStreamWrapper6streamEv:
.LFB4205:
	.file 17 "/home/ndrandal/encultured-workspace/trees/chart-fill-history-regions-computed-by-k/ENC-1897-krn-data/build/_deps/arrow-src/cpp/src/arrow/util/string_util.h"
	.loc 17 37 17 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	.loc 17 37 35
	movq	-8(%rbp), %rax
	movq	8(%rax), %rax
	.loc 17 37 45
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4205:
	.size	_ZN5arrow8internal19StringStreamWrapper6streamEv, .-_ZN5arrow8internal19StringStreamWrapper6streamEv
	.section	.text._ZN5arrow6StatusC2Ev,"axG",@progbits,_ZN5arrow6StatusC5Ev,comdat
	.align 2
	.weak	_ZN5arrow6StatusC2Ev
	.type	_ZN5arrow6StatusC2Ev, @function
_ZN5arrow6StatusC2Ev:
.LFB4214:
	.file 18 "/home/ndrandal/encultured-workspace/trees/chart-fill-history-regions-computed-by-k/ENC-1897-krn-data/build/_deps/arrow-src/cpp/src/arrow/status.h"
	.loc 18 150 13
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
.LBB3757:
	.loc 18 150 33
	movq	-8(%rbp), %rax
	movq	$0, (%rax)
.LBE3757:
	.loc 18 150 50
	nop
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4214:
	.size	_ZN5arrow6StatusC2Ev, .-_ZN5arrow6StatusC2Ev
	.weak	_ZN5arrow6StatusC1Ev
	.set	_ZN5arrow6StatusC1Ev,_ZN5arrow6StatusC2Ev
	.section	.text._ZN5arrow6StatusD2Ev,"axG",@progbits,_ZN5arrow6StatusD5Ev,comdat
	.align 2
	.weak	_ZN5arrow6StatusD2Ev
	.type	_ZN5arrow6StatusD2Ev, @function
_ZN5arrow6StatusD2Ev:
.LFB4217:
	.loc 18 151 3
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3758:
	.loc 18 152 9
	movq	-8(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	setne	%al
	movzbl	%al, %eax
	.loc 18 152 5 discriminator 1
	testq	%rax, %rax
	je	.L68
	.loc 18 153 12
	movq	-8(%rbp), %rax
	movq	(%rax), %rax
	.loc 18 153 20
	movzbl	1(%rax), %eax
	.loc 18 153 11
	xorl	$1, %eax
	.loc 18 153 7
	testb	%al, %al
	je	.L68
	.loc 18 154 20
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZN5arrow6Status11DeleteStateEv@PLT
.L68:
	.loc 18 157 3
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZN5arrow4util19ToStringOstreamableINS_6StatusEED2Ev@PLT
	.loc 18 157 3 is_stmt 0 discriminator 1
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZN5arrow4util18EqualityComparableINS_6StatusEED2Ev@PLT
.LBE3758:
	.loc 18 157 3 discriminator 2
	nop
	.loc 18 157 3
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4217:
	.size	_ZN5arrow6StatusD2Ev, .-_ZN5arrow6StatusD2Ev
	.weak	_ZN5arrow6StatusD1Ev
	.set	_ZN5arrow6StatusD1Ev,_ZN5arrow6StatusD2Ev
	.section	.text._ZN5arrow6Status2OKEv,"axG",@progbits,_ZN5arrow6Status2OKEv,comdat
	.weak	_ZN5arrow6Status2OKEv
	.type	_ZN5arrow6Status2OKEv, @function
_ZN5arrow6Status2OKEv:
.LFB4219:
	.loc 18 180 17 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 18 180 38
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZN5arrow6StatusC1Ev@PLT
	.loc 18 180 41
	movq	-8(%rbp), %rax
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4219:
	.size	_ZN5arrow6Status2OKEv, .-_ZN5arrow6Status2OKEv
	.section	.text._ZNK5arrow6Status2okEv,"axG",@progbits,_ZNK5arrow6Status2okEv,comdat
	.align 2
	.weak	_ZNK5arrow6Status2okEv
	.type	_ZNK5arrow6Status2okEv, @function
_ZNK5arrow6Status2okEv:
.LFB4238:
	.loc 18 288 18
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	.loc 18 288 39
	movq	-8(%rbp), %rax
	movq	(%rax), %rax
	.loc 18 288 56
	testq	%rax, %rax
	sete	%al
	.loc 18 288 59
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4238:
	.size	_ZNK5arrow6Status2okEv, .-_ZNK5arrow6Status2okEv
	.section	.text._ZNSt12__shared_ptrIN5arrow12StatusDetailELN9__gnu_cxx12_Lock_policyE2EED2Ev,"axG",@progbits,_ZNSt12__shared_ptrIN5arrow12StatusDetailELN9__gnu_cxx12_Lock_policyE2EED5Ev,comdat
	.align 2
	.weak	_ZNSt12__shared_ptrIN5arrow12StatusDetailELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.type	_ZNSt12__shared_ptrIN5arrow12StatusDetailELN9__gnu_cxx12_Lock_policyE2EED2Ev, @function
_ZNSt12__shared_ptrIN5arrow12StatusDetailELN9__gnu_cxx12_Lock_policyE2EED2Ev:
.LFB4259:
	.loc 14 1611 7
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3759:
	.loc 14 1611 7
	movq	-8(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rdi
	call	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EED1Ev@PLT
.LBE3759:
	.loc 14 1611 7 is_stmt 0 discriminator 1
	nop
	.loc 14 1611 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4259:
	.size	_ZNSt12__shared_ptrIN5arrow12StatusDetailELN9__gnu_cxx12_Lock_policyE2EED2Ev, .-_ZNSt12__shared_ptrIN5arrow12StatusDetailELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.weak	_ZNSt12__shared_ptrIN5arrow12StatusDetailELN9__gnu_cxx12_Lock_policyE2EED1Ev
	.set	_ZNSt12__shared_ptrIN5arrow12StatusDetailELN9__gnu_cxx12_Lock_policyE2EED1Ev,_ZNSt12__shared_ptrIN5arrow12StatusDetailELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.section	.text._ZNSt10shared_ptrIN5arrow12StatusDetailEED2Ev,"axG",@progbits,_ZNSt10shared_ptrIN5arrow12StatusDetailEED5Ev,comdat
	.align 2
	.weak	_ZNSt10shared_ptrIN5arrow12StatusDetailEED2Ev
	.type	_ZNSt10shared_ptrIN5arrow12StatusDetailEED2Ev, @function
_ZNSt10shared_ptrIN5arrow12StatusDetailEED2Ev:
.LFB4261:
	.file 19 "/usr/include/c++/16/bits/shared_ptr.h"
	.loc 19 175 11 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3760:
	.loc 19 175 11
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12__shared_ptrIN5arrow12StatusDetailELN9__gnu_cxx12_Lock_policyE2EED2Ev@PLT
.LBE3760:
	.loc 19 175 11 is_stmt 0 discriminator 1
	nop
	.loc 19 175 11
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4261:
	.size	_ZNSt10shared_ptrIN5arrow12StatusDetailEED2Ev, .-_ZNSt10shared_ptrIN5arrow12StatusDetailEED2Ev
	.weak	_ZNSt10shared_ptrIN5arrow12StatusDetailEED1Ev
	.set	_ZNSt10shared_ptrIN5arrow12StatusDetailEED1Ev,_ZNSt10shared_ptrIN5arrow12StatusDetailEED2Ev
	.section	.text._ZN5arrow6Status5StateD2Ev,"axG",@progbits,_ZN5arrow6Status5StateD5Ev,comdat
	.align 2
	.weak	_ZN5arrow6Status5StateD2Ev
	.type	_ZN5arrow6Status5StateD2Ev, @function
_ZN5arrow6Status5StateD2Ev:
.LFB4268:
	.loc 18 401 10 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3761:
	.loc 18 401 10
	movq	-8(%rbp), %rax
	addq	$40, %rax
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow12StatusDetailEED1Ev@PLT
	.loc 18 401 10 is_stmt 0 discriminator 1
	movq	-8(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rdi
	call	_ZNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEED1Ev@PLT
.LBE3761:
	.loc 18 401 10 discriminator 2
	nop
	.loc 18 401 10
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4268:
	.size	_ZN5arrow6Status5StateD2Ev, .-_ZN5arrow6Status5StateD2Ev
	.weak	_ZN5arrow6Status5StateD1Ev
	.set	_ZN5arrow6Status5StateD1Ev,_ZN5arrow6Status5StateD2Ev
	.section	.text._ZN5arrow6Status11DeleteStateEv,"axG",@progbits,_ZN5arrow6Status11DeleteStateEv,comdat
	.align 2
	.weak	_ZN5arrow6Status11DeleteStateEv
	.type	_ZN5arrow6Status11DeleteStateEv, @function
_ZN5arrow6Status11DeleteStateEv:
.LFB4266:
	.loc 18 411 8 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	pushq	%rbx
	subq	$24, %rsp
	.cfi_offset 3, -24
	movq	%rdi, -24(%rbp)
	.loc 18 414 5
	movq	-24(%rbp), %rax
	movq	(%rax), %rbx
	testq	%rbx, %rbx
	je	.L78
	.loc 18 414 12 discriminator 1
	movq	%rbx, %rdi
	call	_ZN5arrow6Status5StateD1Ev@PLT
	.loc 18 414 12 is_stmt 0 discriminator 2
	movl	$56, %esi
	movq	%rbx, %rdi
	call	_ZdlPvm@PLT
.L78:
	.loc 18 415 3 is_stmt 1
	nop
	movq	-8(%rbp), %rbx
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4266:
	.size	_ZN5arrow6Status11DeleteStateEv, .-_ZN5arrow6Status11DeleteStateEv
	.section	.text._ZN5arrow6Status8MoveFromERS0_,"axG",@progbits,_ZN5arrow6Status8MoveFromERS0_,comdat
	.align 2
	.weak	_ZN5arrow6Status8MoveFromERS0_
	.type	_ZN5arrow6Status8MoveFromERS0_, @function
_ZN5arrow6Status8MoveFromERS0_:
.LFB4270:
	.loc 18 422 34
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	.loc 18 423 7
	movq	-8(%rbp), %rax
	movq	(%rax), %rax
	testq	%rax, %rax
	setne	%al
	movzbl	%al, %eax
	.loc 18 423 3 discriminator 1
	testq	%rax, %rax
	je	.L80
	.loc 18 424 10
	movq	-8(%rbp), %rax
	movq	(%rax), %rax
	.loc 18 424 18
	movzbl	1(%rax), %eax
	.loc 18 424 9
	xorl	$1, %eax
	.loc 18 424 5
	testb	%al, %al
	je	.L80
	.loc 18 425 18
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZN5arrow6Status11DeleteStateEv@PLT
.L80:
	.loc 18 428 14
	movq	-16(%rbp), %rax
	movq	(%rax), %rdx
	.loc 18 428 10
	movq	-8(%rbp), %rax
	movq	%rdx, (%rax)
	.loc 18 429 12
	movq	-16(%rbp), %rax
	movq	$0, (%rax)
	.loc 18 430 1
	nop
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4270:
	.size	_ZN5arrow6Status8MoveFromERS0_, .-_ZN5arrow6Status8MoveFromERS0_
	.section	.text._ZN5arrow6StatusC2ERKS0_,"axG",@progbits,_ZN5arrow6StatusC5ERKS0_,comdat
	.align 2
	.weak	_ZN5arrow6StatusC2ERKS0_
	.type	_ZN5arrow6StatusC2ERKS0_, @function
_ZN5arrow6StatusC2ERKS0_:
.LFB4272:
	.loc 18 432 1
	.cfi_startproc
	.cfi_personality 0x9b,DW.ref.__gxx_personality_v0
	.cfi_lsda 0x1b,.LLSDA4272
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	pushq	%rbx
	subq	$24, %rsp
	.cfi_offset 3, -24
	movq	%rdi, -24(%rbp)
	movq	%rsi, -32(%rbp)
.LBB3762:
	.loc 18 432 35
	movq	-24(%rbp), %rax
	movq	$0, (%rax)
	.loc 18 432 61
	movq	-32(%rbp), %rdx
	movq	-24(%rbp), %rax
	movq	%rdx, %rsi
	movq	%rax, %rdi
.LEHB0:
	call	_ZN5arrow6Status8CopyFromERKS0_@PLT
.LEHE0:
.LBE3762:
	.loc 18 432 66 discriminator 1
	jmp	.L84
.L83:
.LBB3763:
	.loc 18 432 66 is_stmt 0 discriminator 2
	movq	%rax, %rbx
	movq	-24(%rbp), %rax
	movq	%rax, %rdi
	call	_ZN5arrow4util19ToStringOstreamableINS_6StatusEED2Ev@PLT
	.loc 18 432 66 discriminator 3
	movq	-24(%rbp), %rax
	movq	%rax, %rdi
	call	_ZN5arrow4util18EqualityComparableINS_6StatusEED2Ev@PLT
	movq	%rbx, %rax
	movq	%rax, %rdi
.LEHB1:
	call	_Unwind_Resume@PLT
.LEHE1:
.L84:
.LBE3763:
	.loc 18 432 66
	movq	-8(%rbp), %rbx
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4272:
	.section	.gcc_except_table._ZN5arrow6StatusC2ERKS0_,"aG",@progbits,_ZN5arrow6StatusC5ERKS0_,comdat
.LLSDA4272:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE4272-.LLSDACSB4272
.LLSDACSB4272:
	.uleb128 .LEHB0-.LFB4272
	.uleb128 .LEHE0-.LEHB0
	.uleb128 .L83-.LFB4272
	.uleb128 0
	.uleb128 .LEHB1-.LFB4272
	.uleb128 .LEHE1-.LEHB1
	.uleb128 0
	.uleb128 0
.LLSDACSE4272:
	.section	.text._ZN5arrow6StatusC2ERKS0_,"axG",@progbits,_ZN5arrow6StatusC5ERKS0_,comdat
	.size	_ZN5arrow6StatusC2ERKS0_, .-_ZN5arrow6StatusC2ERKS0_
	.weak	_ZN5arrow6StatusC1ERKS0_
	.set	_ZN5arrow6StatusC1ERKS0_,_ZN5arrow6StatusC2ERKS0_
	.section	.text._ZN5arrow6StatusaSERKS0_,"axG",@progbits,_ZN5arrow6StatusaSERKS0_,comdat
	.align 2
	.weak	_ZN5arrow6StatusaSERKS0_
	.type	_ZN5arrow6StatusaSERKS0_, @function
_ZN5arrow6StatusaSERKS0_:
.LFB4274:
	.loc 18 434 44 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	.loc 18 437 7
	movq	-8(%rbp), %rax
	movq	(%rax), %rdx
	.loc 18 437 19
	movq	-16(%rbp), %rax
	movq	(%rax), %rax
	.loc 18 437 3
	cmpq	%rax, %rdx
	je	.L86
	.loc 18 438 13
	movq	-16(%rbp), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZN5arrow6Status8CopyFromERKS0_@PLT
.L86:
	.loc 18 440 11
	movq	-8(%rbp), %rax
	.loc 18 441 1
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4274:
	.size	_ZN5arrow6StatusaSERKS0_, .-_ZN5arrow6StatusaSERKS0_
	.section	.text._ZN5arrow6StatusC2EOS0_,"axG",@progbits,_ZN5arrow6StatusC5EOS0_,comdat
	.align 2
	.weak	_ZN5arrow6StatusC2EOS0_
	.type	_ZN5arrow6StatusC2EOS0_, @function
_ZN5arrow6StatusC2EOS0_:
.LFB4276:
	.loc 18 443 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
.LBB3764:
	.loc 18 443 48
	movq	-16(%rbp), %rax
	movq	(%rax), %rdx
	.loc 18 443 39
	movq	-8(%rbp), %rax
	movq	%rdx, (%rax)
	.loc 18 443 67
	movq	-16(%rbp), %rax
	movq	$0, (%rax)
.LBE3764:
	.loc 18 443 78
	nop
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4276:
	.size	_ZN5arrow6StatusC2EOS0_, .-_ZN5arrow6StatusC2EOS0_
	.weak	_ZN5arrow6StatusC1EOS0_
	.set	_ZN5arrow6StatusC1EOS0_,_ZN5arrow6StatusC2EOS0_
	.section	.text._ZN5arrow6StatusaSEOS0_,"axG",@progbits,_ZN5arrow6StatusaSEOS0_,comdat
	.align 2
	.weak	_ZN5arrow6StatusaSEOS0_
	.type	_ZN5arrow6StatusaSEOS0_, @function
_ZN5arrow6StatusaSEOS0_:
.LFB4278:
	.loc 18 445 48
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	.loc 18 446 11
	movq	-16(%rbp), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZN5arrow6Status8MoveFromERS0_@PLT
	.loc 18 447 11
	movq	-8(%rbp), %rax
	.loc 18 448 1
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4278:
	.size	_ZN5arrow6StatusaSEOS0_, .-_ZN5arrow6StatusaSEOS0_
	.section	.text._ZN5arrow10IntoStatusINS_6StatusEE8ToStatusEOS1_,"axG",@progbits,_ZN5arrow10IntoStatusINS_6StatusEE8ToStatusEOS1_,comdat
	.weak	_ZN5arrow10IntoStatusINS_6StatusEE8ToStatusEOS1_
	.type	_ZN5arrow10IntoStatusINS_6StatusEE8ToStatusEOS1_, @function
_ZN5arrow10IntoStatusINS_6StatusEE8ToStatusEOS1_:
.LFB4285:
	.loc 18 506 29
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -24(%rbp)
	movq	-24(%rbp), %rax
	movq	%rax, -8(%rbp)
.LBB3765:
.LBB3766:
	.loc 11 139 74
	movq	-8(%rbp), %rax
.LBE3766:
.LBE3765:
	.loc 18 506 75
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4285:
	.size	_ZN5arrow10IntoStatusINS_6StatusEE8ToStatusEOS1_, .-_ZN5arrow10IntoStatusINS_6StatusEE8ToStatusEOS1_
	.section	.rodata
	.align 8
	.type	_ZN5arrowL23kDefaultBufferAlignmentE, @object
	.size	_ZN5arrowL23kDefaultBufferAlignmentE, 8
_ZN5arrowL23kDefaultBufferAlignmentE:
	.quad	64
	.align 4
	.type	_ZN5arrowL24kDeviceAllocationTypeMaxE, @object
	.size	_ZN5arrowL24kDeviceAllocationTypeMaxE, 4
_ZN5arrowL24kDeviceAllocationTypeMaxE:
	.long	16
	.type	_ZN5arrow4util8internalL14kNonNullFillerE, @object
	.size	_ZN5arrow4util8internalL14kNonNullFillerE, 1
_ZN5arrow4util8internalL14kNonNullFillerE:
	.zero	1
	.section	.text._ZNSt12_Vector_baseIN5arrow14DataTypeLayout10BufferSpecESaIS2_EE12_Vector_implD2Ev,"axG",@progbits,_ZNSt12_Vector_baseIN5arrow14DataTypeLayout10BufferSpecESaIS2_EE12_Vector_implD5Ev,comdat
	.align 2
	.weak	_ZNSt12_Vector_baseIN5arrow14DataTypeLayout10BufferSpecESaIS2_EE12_Vector_implD2Ev
	.type	_ZNSt12_Vector_baseIN5arrow14DataTypeLayout10BufferSpecESaIS2_EE12_Vector_implD2Ev, @function
_ZNSt12_Vector_baseIN5arrow14DataTypeLayout10BufferSpecESaIS2_EE12_Vector_implD2Ev:
.LFB4845:
	.file 20 "/usr/include/c++/16/bits/stl_vector.h"
	.loc 20 139 14
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -24(%rbp)
	movq	-24(%rbp), %rax
	movq	%rax, -8(%rbp)
.LBB3767:
.LBB3768:
.LBB3769:
	.loc 9 189 39
	nop
.LBE3769:
.LBE3768:
.LBE3767:
	.loc 20 139 14 discriminator 1
	nop
	.loc 20 139 14 is_stmt 0
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4845:
	.size	_ZNSt12_Vector_baseIN5arrow14DataTypeLayout10BufferSpecESaIS2_EE12_Vector_implD2Ev, .-_ZNSt12_Vector_baseIN5arrow14DataTypeLayout10BufferSpecESaIS2_EE12_Vector_implD2Ev
	.weak	_ZNSt12_Vector_baseIN5arrow14DataTypeLayout10BufferSpecESaIS2_EE12_Vector_implD1Ev
	.set	_ZNSt12_Vector_baseIN5arrow14DataTypeLayout10BufferSpecESaIS2_EE12_Vector_implD1Ev,_ZNSt12_Vector_baseIN5arrow14DataTypeLayout10BufferSpecESaIS2_EE12_Vector_implD2Ev
	.section	.text._ZNK5arrow8DataType2idEv,"axG",@progbits,_ZNK5arrow8DataType2idEv,comdat
	.align 2
	.weak	_ZNK5arrow8DataType2idEv
	.type	_ZNK5arrow8DataType2idEv, @function
_ZNK5arrow8DataType2idEv:
.LFB4873:
	.file 21 "/home/ndrandal/encultured-workspace/trees/chart-fill-history-regions-computed-by-k/ENC-1897-krn-data/build/_deps/arrow-src/cpp/src/arrow/type.h"
	.loc 21 181 24 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	.loc 21 181 44
	movq	-8(%rbp), %rax
	movl	40(%rax), %eax
	.loc 21 181 49
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4873:
	.size	_ZNK5arrow8DataType2idEv, .-_ZNK5arrow8DataType2idEv
	.section	.text._ZNSt12__shared_ptrIN5arrow8DataTypeELN9__gnu_cxx12_Lock_policyE2EED2Ev,"axG",@progbits,_ZNSt12__shared_ptrIN5arrow8DataTypeELN9__gnu_cxx12_Lock_policyE2EED5Ev,comdat
	.align 2
	.weak	_ZNSt12__shared_ptrIN5arrow8DataTypeELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.type	_ZNSt12__shared_ptrIN5arrow8DataTypeELN9__gnu_cxx12_Lock_policyE2EED2Ev, @function
_ZNSt12__shared_ptrIN5arrow8DataTypeELN9__gnu_cxx12_Lock_policyE2EED2Ev:
.LFB4880:
	.loc 14 1611 7
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3770:
	.loc 14 1611 7
	movq	-8(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rdi
	call	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EED1Ev@PLT
.LBE3770:
	.loc 14 1611 7 is_stmt 0 discriminator 1
	nop
	.loc 14 1611 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4880:
	.size	_ZNSt12__shared_ptrIN5arrow8DataTypeELN9__gnu_cxx12_Lock_policyE2EED2Ev, .-_ZNSt12__shared_ptrIN5arrow8DataTypeELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.weak	_ZNSt12__shared_ptrIN5arrow8DataTypeELN9__gnu_cxx12_Lock_policyE2EED1Ev
	.set	_ZNSt12__shared_ptrIN5arrow8DataTypeELN9__gnu_cxx12_Lock_policyE2EED1Ev,_ZNSt12__shared_ptrIN5arrow8DataTypeELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.section	.text._ZNSt10shared_ptrIN5arrow8DataTypeEED2Ev,"axG",@progbits,_ZNSt10shared_ptrIN5arrow8DataTypeEED5Ev,comdat
	.align 2
	.weak	_ZNSt10shared_ptrIN5arrow8DataTypeEED2Ev
	.type	_ZNSt10shared_ptrIN5arrow8DataTypeEED2Ev, @function
_ZNSt10shared_ptrIN5arrow8DataTypeEED2Ev:
.LFB4882:
	.loc 19 175 11 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3771:
	.loc 19 175 11
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12__shared_ptrIN5arrow8DataTypeELN9__gnu_cxx12_Lock_policyE2EED2Ev@PLT
.LBE3771:
	.loc 19 175 11 is_stmt 0 discriminator 1
	nop
	.loc 19 175 11
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4882:
	.size	_ZNSt10shared_ptrIN5arrow8DataTypeEED2Ev, .-_ZNSt10shared_ptrIN5arrow8DataTypeEED2Ev
	.weak	_ZNSt10shared_ptrIN5arrow8DataTypeEED1Ev
	.set	_ZNSt10shared_ptrIN5arrow8DataTypeEED1Ev,_ZNSt10shared_ptrIN5arrow8DataTypeEED2Ev
	.section	.text._ZNK5arrow8DataType12GetSharedPtrEv,"axG",@progbits,_ZNK5arrow8DataType12GetSharedPtrEv,comdat
	.align 2
	.weak	_ZNK5arrow8DataType12GetSharedPtrEv
	.type	_ZNK5arrow8DataType12GetSharedPtrEv, @function
_ZNK5arrow8DataType12GetSharedPtrEv:
.LFB4877:
	.loc 21 201 29 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	.loc 21 202 58
	movq	-16(%rbp), %rax
	leaq	24(%rax), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt23enable_shared_from_thisIN5arrow8DataTypeEE16shared_from_thisEv@PLT
	.loc 21 203 3
	movq	-8(%rbp), %rax
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4877:
	.size	_ZNK5arrow8DataType12GetSharedPtrEv, .-_ZNK5arrow8DataType12GetSharedPtrEv
	.section	.text._ZN5arrow10TypeHolderC2ESt10shared_ptrINS_8DataTypeEE,"axG",@progbits,_ZN5arrow10TypeHolderC5ESt10shared_ptrINS_8DataTypeEE,comdat
	.align 2
	.weak	_ZN5arrow10TypeHolderC2ESt10shared_ptrINS_8DataTypeEE
	.type	_ZN5arrow10TypeHolderC2ESt10shared_ptrINS_8DataTypeEE, @function
_ZN5arrow10TypeHolderC2ESt10shared_ptrINS_8DataTypeEE:
.LFB4886:
	.loc 21 232 3
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$32, %rsp
	movq	%rdi, -24(%rbp)
	movq	%rsi, -32(%rbp)
.LBB3772:
	.loc 21 233 28
	movq	-32(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNKSt12__shared_ptrIN5arrow8DataTypeELN9__gnu_cxx12_Lock_policyE2EE3getEv@PLT
	.loc 21 233 9 discriminator 1
	movq	-24(%rbp), %rdx
	movq	%rax, (%rdx)
	.loc 21 233 33 discriminator 1
	movq	-24(%rbp), %rax
	leaq	8(%rax), %rdx
	movq	-32(%rbp), %rax
	movq	%rax, -8(%rbp)
.LBB3773:
.LBB3774:
	.loc 11 139 74
	movq	-8(%rbp), %rax
.LBE3774:
.LBE3773:
	.loc 21 233 33 discriminator 2
	movq	%rax, %rsi
	movq	%rdx, %rdi
	call	_ZNSt10shared_ptrIN5arrow8DataTypeEEC1EOS2_@PLT
.LBE3772:
	.loc 21 233 68 discriminator 3
	nop
	.loc 21 233 68 is_stmt 0
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4886:
	.size	_ZN5arrow10TypeHolderC2ESt10shared_ptrINS_8DataTypeEE, .-_ZN5arrow10TypeHolderC2ESt10shared_ptrINS_8DataTypeEE
	.weak	_ZN5arrow10TypeHolderC1ESt10shared_ptrINS_8DataTypeEE
	.set	_ZN5arrow10TypeHolderC1ESt10shared_ptrINS_8DataTypeEE,_ZN5arrow10TypeHolderC2ESt10shared_ptrINS_8DataTypeEE
	.section	.text._ZNK5arrow10TypeHolder12GetSharedPtrEv,"axG",@progbits,_ZNK5arrow10TypeHolder12GetSharedPtrEv,comdat
	.align 2
	.weak	_ZNK5arrow10TypeHolder12GetSharedPtrEv
	.type	_ZNK5arrow10TypeHolder12GetSharedPtrEv, @function
_ZNK5arrow10TypeHolder12GetSharedPtrEv:
.LFB4892:
	.loc 21 240 29 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	.loc 21 241 18
	movq	-16(%rbp), %rax
	movq	(%rax), %rax
	.loc 21 241 34
	testq	%rax, %rax
	je	.L104
	.loc 21 241 42 discriminator 1
	movq	-16(%rbp), %rax
	movq	(%rax), %rdx
	.loc 21 241 65 discriminator 1
	movq	-8(%rbp), %rax
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNK5arrow8DataType12GetSharedPtrEv@PLT
	.loc 21 241 65 is_stmt 0 discriminator 3
	jmp	.L106
.L104:
	.loc 21 241 65 discriminator 2
	movq	-8(%rbp), %rax
	movl	$0, %esi
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow8DataTypeEEC1EDn@PLT
.L106:
	.loc 21 241 65 discriminator 4
	nop
	.loc 21 242 3 is_stmt 1
	movq	-8(%rbp), %rax
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4892:
	.size	_ZNK5arrow10TypeHolder12GetSharedPtrEv, .-_ZNK5arrow10TypeHolder12GetSharedPtrEv
	.section	.text._ZN5arrow14DataTypeLayoutD2Ev,"axG",@progbits,_ZN5arrow14DataTypeLayoutD5Ev,comdat
	.align 2
	.weak	_ZN5arrow14DataTypeLayoutD2Ev
	.type	_ZN5arrow14DataTypeLayoutD2Ev, @function
_ZN5arrow14DataTypeLayoutD2Ev:
.LFB4942:
	.loc 21 93 21
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3775:
	.loc 21 93 21
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt6vectorIN5arrow14DataTypeLayout10BufferSpecESaIS2_EED1Ev@PLT
.LBE3775:
	.loc 21 93 21 is_stmt 0 discriminator 1
	nop
	.loc 21 93 21
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE4942:
	.size	_ZN5arrow14DataTypeLayoutD2Ev, .-_ZN5arrow14DataTypeLayoutD2Ev
	.weak	_ZN5arrow14DataTypeLayoutD1Ev
	.set	_ZN5arrow14DataTypeLayoutD1Ev,_ZN5arrow14DataTypeLayoutD2Ev
	.section	.rodata
	.align 8
	.type	_ZN5arrowL18kBinaryMemoryLimitE, @object
	.size	_ZN5arrowL18kBinaryMemoryLimitE, 8
_ZN5arrowL18kBinaryMemoryLimitE:
	.quad	2147483646
	.section	.text._ZNSt12_Vector_baseIiSaIiEE12_Vector_implD2Ev,"axG",@progbits,_ZNSt12_Vector_baseIiSaIiEE12_Vector_implD5Ev,comdat
	.align 2
	.weak	_ZNSt12_Vector_baseIiSaIiEE12_Vector_implD2Ev
	.type	_ZNSt12_Vector_baseIiSaIiEE12_Vector_implD2Ev, @function
_ZNSt12_Vector_baseIiSaIiEE12_Vector_implD2Ev:
.LFB5256:
	.loc 20 139 14 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -24(%rbp)
	movq	-24(%rbp), %rax
	movq	%rax, -8(%rbp)
.LBB3776:
.LBB3777:
.LBB3778:
	.loc 9 189 39
	nop
.LBE3778:
.LBE3777:
.LBE3776:
	.loc 20 139 14 discriminator 1
	nop
	.loc 20 139 14 is_stmt 0
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE5256:
	.size	_ZNSt12_Vector_baseIiSaIiEE12_Vector_implD2Ev, .-_ZNSt12_Vector_baseIiSaIiEE12_Vector_implD2Ev
	.weak	_ZNSt12_Vector_baseIiSaIiEE12_Vector_implD1Ev
	.set	_ZNSt12_Vector_baseIiSaIiEE12_Vector_implD1Ev,_ZNSt12_Vector_baseIiSaIiEE12_Vector_implD2Ev
	.section	.text._ZNSt12_Vector_baseIiSaIiEEC2Ev,"axG",@progbits,_ZNSt12_Vector_baseIiSaIiEEC5Ev,comdat
	.align 2
	.weak	_ZNSt12_Vector_baseIiSaIiEEC2Ev
	.type	_ZNSt12_Vector_baseIiSaIiEEC2Ev, @function
_ZNSt12_Vector_baseIiSaIiEEC2Ev:
.LFB5342:
	.loc 20 321 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3779:
	.loc 20 321 7
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12_Vector_baseIiSaIiEE12_Vector_implC1EvQ26is_default_constructible_vIN9__gnu_cxx14__alloc_traitsIT0_NS5_10value_typeEE6rebindIT_E5otherEE@PLT
.LBE3779:
	.loc 20 321 7 is_stmt 0 discriminator 1
	nop
	.loc 20 321 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE5342:
	.size	_ZNSt12_Vector_baseIiSaIiEEC2Ev, .-_ZNSt12_Vector_baseIiSaIiEEC2Ev
	.weak	_ZNSt12_Vector_baseIiSaIiEEC1Ev
	.set	_ZNSt12_Vector_baseIiSaIiEEC1Ev,_ZNSt12_Vector_baseIiSaIiEEC2Ev
	.section	.text._ZNSt6vectorIiSaIiEEC2Ev,"axG",@progbits,_ZNSt6vectorIiSaIiEEC5Ev,comdat
	.align 2
	.weak	_ZNSt6vectorIiSaIiEEC2Ev
	.type	_ZNSt6vectorIiSaIiEEC2Ev, @function
_ZNSt6vectorIiSaIiEEC2Ev:
.LFB5344:
	.loc 20 551 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3780:
	.loc 20 551 7
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12_Vector_baseIiSaIiEEC2Ev@PLT
.LBE3780:
	.loc 20 551 7 is_stmt 0 discriminator 1
	nop
	.loc 20 551 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE5344:
	.size	_ZNSt6vectorIiSaIiEEC2Ev, .-_ZNSt6vectorIiSaIiEEC2Ev
	.weak	_ZNSt6vectorIiSaIiEEC1Ev
	.set	_ZNSt6vectorIiSaIiEEC1Ev,_ZNSt6vectorIiSaIiEEC2Ev
	.section	.text._ZN5arrow8internal24may_have_validity_bitmapENS_4Type4typeE,"axG",@progbits,_ZN5arrow8internal24may_have_validity_bitmapENS_4Type4typeE,comdat
	.weak	_ZN5arrow8internal24may_have_validity_bitmapENS_4Type4typeE
	.type	_ZN5arrow8internal24may_have_validity_bitmapENS_4Type4typeE, @function
_ZN5arrow8internal24may_have_validity_bitmapENS_4Type4typeE:
.LFB5386:
	.loc 21 2566 56 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movl	%edi, -4(%rbp)
	.loc 21 2567 11
	movl	-4(%rbp), %eax
	.loc 21 2567 3
	cmpl	$38, %eax
	je	.L112
	cmpl	$38, %eax
	jg	.L113
	testl	%eax, %eax
	je	.L112
	testl	%eax, %eax
	js	.L113
	subl	$27, %eax
	cmpl	$1, %eax
	ja	.L113
.L112:
	.loc 21 2572 14
	movl	$0, %eax
	jmp	.L114
.L113:
	.loc 21 2574 14
	movl	$1, %eax
.L114:
	.loc 21 2576 1
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE5386:
	.size	_ZN5arrow8internal24may_have_validity_bitmapENS_4Type4typeE, .-_ZN5arrow8internal24may_have_validity_bitmapENS_4Type4typeE
	.section	.text._ZNKSt14_Function_base8_M_emptyEv,"axG",@progbits,_ZNKSt14_Function_base8_M_emptyEv,comdat
	.align 2
	.weak	_ZNKSt14_Function_base8_M_emptyEv
	.type	_ZNKSt14_Function_base8_M_emptyEv, @function
_ZNKSt14_Function_base8_M_emptyEv:
.LFB5429:
	.file 22 "/usr/include/c++/16/bits/std_function.h"
	.loc 22 252 10
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	.loc 22 252 37
	movq	-8(%rbp), %rax
	movq	16(%rax), %rax
	testq	%rax, %rax
	sete	%al
	.loc 22 252 49
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE5429:
	.size	_ZNKSt14_Function_base8_M_emptyEv, .-_ZNKSt14_Function_base8_M_emptyEv
	.section	.text._ZSt3minImERKT_S2_S2_,"axG",@progbits,_ZSt3minImERKT_S2_S2_,comdat
	.weak	_ZSt3minImERKT_S2_S2_
	.type	_ZSt3minImERKT_S2_S2_, @function
_ZSt3minImERKT_S2_S2_:
.LFB5509:
	.loc 13 232 5
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	.loc 13 237 15
	movq	-16(%rbp), %rax
	movq	(%rax), %rdx
	movq	-8(%rbp), %rax
	movq	(%rax), %rax
	.loc 13 237 7
	cmpq	%rax, %rdx
	jnb	.L118
	.loc 13 238 9
	movq	-16(%rbp), %rax
	jmp	.L119
.L118:
	.loc 13 239 14
	movq	-8(%rbp), %rax
.L119:
	.loc 13 240 5
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE5509:
	.size	_ZSt3minImERKT_S2_S2_, .-_ZSt3minImERKT_S2_S2_
	.section	.text._ZNK5arrow6Device6is_cpuEv,"axG",@progbits,_ZNK5arrow6Device6is_cpuEv,comdat
	.align 2
	.weak	_ZNK5arrow6Device6is_cpuEv
	.type	_ZNK5arrow6Device6is_cpuEv, @function
_ZNK5arrow6Device6is_cpuEv:
.LFB5998:
	.file 23 "/home/ndrandal/encultured-workspace/trees/chart-fill-history-regions-computed-by-k/ENC-1897-krn-data/build/_deps/arrow-src/cpp/src/arrow/device.h"
	.loc 23 74 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	.loc 23 74 32
	movq	-8(%rbp), %rax
	movzbl	24(%rax), %eax
	.loc 23 74 41
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE5998:
	.size	_ZNK5arrow6Device6is_cpuEv, .-_ZNK5arrow6Device6is_cpuEv
	.section	.text._ZNK5arrow13MemoryManager6deviceEv,"axG",@progbits,_ZNK5arrow13MemoryManager6deviceEv,comdat
	.align 2
	.weak	_ZNK5arrow13MemoryManager6deviceEv
	.type	_ZNK5arrow13MemoryManager6deviceEv, @function
_ZNK5arrow13MemoryManager6deviceEv:
.LFB6014:
	.loc 23 184 34
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	.loc 23 184 58
	movq	-8(%rbp), %rax
	addq	$24, %rax
	.loc 23 184 67
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6014:
	.size	_ZNK5arrow13MemoryManager6deviceEv, .-_ZNK5arrow13MemoryManager6deviceEv
	.section	.text._ZNK5arrow13MemoryManager6is_cpuEv,"axG",@progbits,_ZNK5arrow13MemoryManager6is_cpuEv,comdat
	.align 2
	.weak	_ZNK5arrow13MemoryManager6is_cpuEv
	.type	_ZNK5arrow13MemoryManager6is_cpuEv, @function
_ZNK5arrow13MemoryManager6is_cpuEv:
.LFB6015:
	.loc 23 190 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 23 190 32
	movq	-8(%rbp), %rax
	addq	$24, %rax
	.loc 23 190 47
	movq	%rax, %rdi
	call	_ZNKSt19__shared_ptr_accessIN5arrow6DeviceELN9__gnu_cxx12_Lock_policyE2ELb0ELb0EEptEv@PLT
	.loc 23 190 47 is_stmt 0 discriminator 1
	movq	%rax, %rdi
	call	_ZNK5arrow6Device6is_cpuEv@PLT
	.loc 23 190 51 is_stmt 1
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6015:
	.size	_ZNK5arrow13MemoryManager6is_cpuEv, .-_ZNK5arrow13MemoryManager6is_cpuEv
	.section	.text._ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EED2Ev,"axG",@progbits,_ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EED5Ev,comdat
	.align 2
	.weak	_ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.type	_ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EED2Ev, @function
_ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EED2Ev:
.LFB6080:
	.loc 14 1611 7
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3781:
	.loc 14 1611 7
	movq	-8(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rdi
	call	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EED1Ev@PLT
.LBE3781:
	.loc 14 1611 7 is_stmt 0 discriminator 1
	nop
	.loc 14 1611 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6080:
	.size	_ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EED2Ev, .-_ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.weak	_ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EED1Ev
	.set	_ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EED1Ev,_ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.section	.text._ZNSt10shared_ptrIN5arrow6BufferEED2Ev,"axG",@progbits,_ZNSt10shared_ptrIN5arrow6BufferEED5Ev,comdat
	.align 2
	.weak	_ZNSt10shared_ptrIN5arrow6BufferEED2Ev
	.type	_ZNSt10shared_ptrIN5arrow6BufferEED2Ev, @function
_ZNSt10shared_ptrIN5arrow6BufferEED2Ev:
.LFB6082:
	.loc 19 175 11 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3782:
	.loc 19 175 11
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EED2Ev@PLT
.LBE3782:
	.loc 19 175 11 is_stmt 0 discriminator 1
	nop
	.loc 19 175 11
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6082:
	.size	_ZNSt10shared_ptrIN5arrow6BufferEED2Ev, .-_ZNSt10shared_ptrIN5arrow6BufferEED2Ev
	.weak	_ZNSt10shared_ptrIN5arrow6BufferEED1Ev
	.set	_ZNSt10shared_ptrIN5arrow6BufferEED1Ev,_ZNSt10shared_ptrIN5arrow6BufferEED2Ev
	.section	.text._ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EED2Ev,"axG",@progbits,_ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EED5Ev,comdat
	.align 2
	.weak	_ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.type	_ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EED2Ev, @function
_ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EED2Ev:
.LFB6086:
	.loc 14 1611 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3783:
	.loc 14 1611 7
	movq	-8(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rdi
	call	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EED1Ev@PLT
.LBE3783:
	.loc 14 1611 7 is_stmt 0 discriminator 1
	nop
	.loc 14 1611 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6086:
	.size	_ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EED2Ev, .-_ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.weak	_ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EED1Ev
	.set	_ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EED1Ev,_ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.section	.text._ZNSt10shared_ptrIN5arrow13MemoryManagerEED2Ev,"axG",@progbits,_ZNSt10shared_ptrIN5arrow13MemoryManagerEED5Ev,comdat
	.align 2
	.weak	_ZNSt10shared_ptrIN5arrow13MemoryManagerEED2Ev
	.type	_ZNSt10shared_ptrIN5arrow13MemoryManagerEED2Ev, @function
_ZNSt10shared_ptrIN5arrow13MemoryManagerEED2Ev:
.LFB6088:
	.loc 19 175 11 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3784:
	.loc 19 175 11
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EED2Ev@PLT
.LBE3784:
	.loc 19 175 11 is_stmt 0 discriminator 1
	nop
	.loc 19 175 11
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6088:
	.size	_ZNSt10shared_ptrIN5arrow13MemoryManagerEED2Ev, .-_ZNSt10shared_ptrIN5arrow13MemoryManagerEED2Ev
	.weak	_ZNSt10shared_ptrIN5arrow13MemoryManagerEED1Ev
	.set	_ZNSt10shared_ptrIN5arrow13MemoryManagerEED1Ev,_ZNSt10shared_ptrIN5arrow13MemoryManagerEED2Ev
	.section	.text._ZN5arrow6BufferC2EPKhl,"axG",@progbits,_ZN5arrow6BufferC5EPKhl,comdat
	.align 2
	.weak	_ZN5arrow6BufferC2EPKhl
	.type	_ZN5arrow6BufferC2EPKhl, @function
_ZN5arrow6BufferC2EPKhl:
.LFB6090:
	.file 24 "/home/ndrandal/encultured-workspace/trees/chart-fill-history-regions-computed-by-k/ENC-1897-krn-data/build/_deps/arrow-src/cpp/src/arrow/buffer.h"
	.loc 24 62 3 is_stmt 1
	.cfi_startproc
	.cfi_personality 0x9b,DW.ref.__gxx_personality_v0
	.cfi_lsda 0x1b,.LLSDA6090
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	pushq	%rbx
	subq	$56, %rsp
	.cfi_offset 3, -24
	movq	%rdi, -40(%rbp)
	movq	%rsi, -48(%rbp)
	movq	%rdx, -56(%rbp)
.LBB3785:
	.loc 24 68 48
	movq	_ZTVN5arrow6BufferE@GOTPCREL(%rip), %rax
	leaq	16(%rax), %rdx
	movq	-40(%rbp), %rax
	movq	%rdx, (%rax)
	.loc 24 63 9
	movq	-40(%rbp), %rax
	movb	$0, 8(%rax)
	.loc 24 64 9
	movq	-40(%rbp), %rax
	movb	$1, 9(%rax)
	.loc 24 65 9
	movq	-40(%rbp), %rax
	movq	-48(%rbp), %rdx
	movq	%rdx, 16(%rax)
	.loc 24 66 9
	movq	-40(%rbp), %rax
	movq	-56(%rbp), %rdx
	movq	%rdx, 24(%rax)
	.loc 24 67 9
	movq	-40(%rbp), %rax
	movq	-56(%rbp), %rdx
	movq	%rdx, 32(%rax)
	.loc 24 68 9
	movq	-40(%rbp), %rax
	movb	$1, 40(%rax)
	.loc 24 68 48
	movq	-40(%rbp), %rax
	addq	$48, %rax
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow6BufferEEC1Ev@PLT
	.loc 24 68 48 is_stmt 0 discriminator 1
	movq	-40(%rbp), %rax
	addq	$64, %rax
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow13MemoryManagerEEC1Ev@PLT
	.loc 24 69 48 is_stmt 1
	leaq	-32(%rbp), %rax
	movq	%rax, %rdi
.LEHB2:
	call	_ZN5arrow26default_cpu_memory_managerEv@PLT
.LEHE2:
	.loc 24 69 21 discriminator 1
	leaq	-32(%rbp), %rdx
	movq	-40(%rbp), %rax
	movq	%rdx, %rsi
	movq	%rax, %rdi
.LEHB3:
	call	_ZN5arrow6Buffer16SetMemoryManagerESt10shared_ptrINS_13MemoryManagerEE@PLT
.LEHE3:
	.loc 24 69 48 discriminator 2
	leaq	-32(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow13MemoryManagerEED1Ev@PLT
.LBE3785:
	.loc 24 70 3
	jmp	.L135
.L134:
.LBB3786:
	.loc 24 69 48 discriminator 4
	movq	%rax, %rbx
	leaq	-32(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow13MemoryManagerEED1Ev@PLT
	jmp	.L132
.L133:
	.loc 24 70 3 discriminator 1
	movq	%rax, %rbx
.L132:
	movq	-40(%rbp), %rax
	addq	$64, %rax
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow13MemoryManagerEED1Ev@PLT
	.loc 24 70 3 is_stmt 0 discriminator 2
	movq	-40(%rbp), %rax
	addq	$48, %rax
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow6BufferEED1Ev@PLT
	movq	%rbx, %rax
	movq	%rax, %rdi
.LEHB4:
	call	_Unwind_Resume@PLT
.LEHE4:
.L135:
.LBE3786:
	.loc 24 70 3
	movq	-8(%rbp), %rbx
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6090:
	.section	.gcc_except_table._ZN5arrow6BufferC2EPKhl,"aG",@progbits,_ZN5arrow6BufferC5EPKhl,comdat
.LLSDA6090:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE6090-.LLSDACSB6090
.LLSDACSB6090:
	.uleb128 .LEHB2-.LFB6090
	.uleb128 .LEHE2-.LEHB2
	.uleb128 .L133-.LFB6090
	.uleb128 0
	.uleb128 .LEHB3-.LFB6090
	.uleb128 .LEHE3-.LEHB3
	.uleb128 .L134-.LFB6090
	.uleb128 0
	.uleb128 .LEHB4-.LFB6090
	.uleb128 .LEHE4-.LEHB4
	.uleb128 0
	.uleb128 0
.LLSDACSE6090:
	.section	.text._ZN5arrow6BufferC2EPKhl,"axG",@progbits,_ZN5arrow6BufferC5EPKhl,comdat
	.size	_ZN5arrow6BufferC2EPKhl, .-_ZN5arrow6BufferC2EPKhl
	.weak	_ZN5arrow6BufferC1EPKhl
	.set	_ZN5arrow6BufferC1EPKhl,_ZN5arrow6BufferC2EPKhl
	.section	.text._ZN5arrow6BufferD2Ev,"axG",@progbits,_ZN5arrow6BufferD5Ev,comdat
	.align 2
	.weak	_ZN5arrow6BufferD2Ev
	.type	_ZN5arrow6BufferD2Ev, @function
_ZN5arrow6BufferD2Ev:
.LFB6099:
	.loc 24 105 11 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3787:
	.loc 24 105 11
	movq	_ZTVN5arrow6BufferE@GOTPCREL(%rip), %rax
	leaq	16(%rax), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, (%rax)
	movq	-8(%rbp), %rax
	addq	$64, %rax
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow13MemoryManagerEED1Ev@PLT
	.loc 24 105 11 is_stmt 0 discriminator 1
	movq	-8(%rbp), %rax
	addq	$48, %rax
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow6BufferEED1Ev@PLT
.LBE3787:
	.loc 24 105 11 discriminator 2
	nop
	.loc 24 105 11
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6099:
	.size	_ZN5arrow6BufferD2Ev, .-_ZN5arrow6BufferD2Ev
	.weak	_ZN5arrow6BufferD1Ev
	.set	_ZN5arrow6BufferD1Ev,_ZN5arrow6BufferD2Ev
	.section	.text._ZN5arrow6BufferD0Ev,"axG",@progbits,_ZN5arrow6BufferD5Ev,comdat
	.align 2
	.weak	_ZN5arrow6BufferD0Ev
	.type	_ZN5arrow6BufferD0Ev, @function
_ZN5arrow6BufferD0Ev:
.LFB6101:
	.loc 24 105 11 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 24 105 11
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZN5arrow6BufferD1Ev@PLT
	.loc 24 105 11 is_stmt 0 discriminator 1
	movq	-8(%rbp), %rax
	movl	$80, %esi
	movq	%rax, %rdi
	call	_ZdlPvm@PLT
	.loc 24 105 11
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6101:
	.size	_ZN5arrow6BufferD0Ev, .-_ZN5arrow6BufferD0Ev
	.section	.text._ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_,"axG",@progbits,_ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EEC5ERKS4_,comdat
	.align 2
	.weak	_ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_
	.type	_ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_, @function
_ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_:
.LFB6111:
	.loc 14 1609 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
.LBB3788:
	.loc 14 1609 7
	movq	-16(%rbp), %rax
	movq	(%rax), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, (%rax)
	movq	-8(%rbp), %rax
	addq	$8, %rax
	movq	-16(%rbp), %rdx
	addq	$8, %rdx
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1ERKS2_@PLT
.LBE3788:
	.loc 14 1609 7 is_stmt 0 discriminator 1
	nop
	.loc 14 1609 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6111:
	.size	_ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_, .-_ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_
	.weak	_ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EEC1ERKS4_
	.set	_ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EEC1ERKS4_,_ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_
	.section	.text._ZNSt10shared_ptrIN5arrow13MemoryManagerEEC2ERKS2_,"axG",@progbits,_ZNSt10shared_ptrIN5arrow13MemoryManagerEEC5ERKS2_,comdat
	.align 2
	.weak	_ZNSt10shared_ptrIN5arrow13MemoryManagerEEC2ERKS2_
	.type	_ZNSt10shared_ptrIN5arrow13MemoryManagerEEC2ERKS2_, @function
_ZNSt10shared_ptrIN5arrow13MemoryManagerEEC2ERKS2_:
.LFB6113:
	.loc 19 203 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
.LBB3789:
	.loc 19 203 7
	movq	-8(%rbp), %rax
	movq	-16(%rbp), %rdx
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt12__shared_ptrIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_@PLT
.LBE3789:
	.loc 19 203 7 is_stmt 0 discriminator 1
	nop
	.loc 19 203 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6113:
	.size	_ZNSt10shared_ptrIN5arrow13MemoryManagerEEC2ERKS2_, .-_ZNSt10shared_ptrIN5arrow13MemoryManagerEEC2ERKS2_
	.weak	_ZNSt10shared_ptrIN5arrow13MemoryManagerEEC1ERKS2_
	.set	_ZNSt10shared_ptrIN5arrow13MemoryManagerEEC1ERKS2_,_ZNSt10shared_ptrIN5arrow13MemoryManagerEEC2ERKS2_
	.section	.text._ZN5arrow6BufferC2ESt10shared_ptrIS0_Ell,"axG",@progbits,_ZN5arrow6BufferC5ESt10shared_ptrIS0_Ell,comdat
	.align 2
	.weak	_ZN5arrow6BufferC2ESt10shared_ptrIS0_Ell
	.type	_ZN5arrow6BufferC2ESt10shared_ptrIS0_Ell, @function
_ZN5arrow6BufferC2ESt10shared_ptrIS0_Ell:
.LFB6115:
	.loc 24 114 3 is_stmt 1
	.cfi_startproc
	.cfi_personality 0x9b,DW.ref.__gxx_personality_v0
	.cfi_lsda 0x1b,.LLSDA6115
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	pushq	%rbx
	subq	$72, %rsp
	.cfi_offset 3, -24
	movq	%rdi, -56(%rbp)
	movq	%rsi, -64(%rbp)
	movq	%rdx, -72(%rbp)
	movq	%rcx, -80(%rbp)
.LBB3790:
	.loc 24 115 22
	movq	-64(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNKSt19__shared_ptr_accessIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2ELb0ELb0EEptEv@PLT
	.loc 24 115 24 discriminator 1
	movq	16(%rax), %rdx
	.loc 24 115 32 discriminator 1
	movq	-72(%rbp), %rax
	.loc 24 115 44 discriminator 1
	leaq	(%rdx,%rax), %rcx
	movq	-80(%rbp), %rdx
	movq	-56(%rbp), %rax
	movq	%rcx, %rsi
	movq	%rax, %rdi
.LEHB5:
	call	_ZN5arrow6BufferC1EPKhl@PLT
.LEHE5:
	movq	-64(%rbp), %rax
	movq	%rax, -24(%rbp)
.LBB3791:
.LBB3792:
	.loc 11 139 74
	movq	-24(%rbp), %rax
.LBE3792:
.LBE3791:
	.loc 24 116 31 discriminator 1
	movq	-56(%rbp), %rdx
	addq	$48, %rdx
	movq	%rax, %rsi
	movq	%rdx, %rdi
	call	_ZNSt10shared_ptrIN5arrow6BufferEEaSEOS2_@PLT
	.loc 24 117 22
	movq	-56(%rbp), %rax
	addq	$48, %rax
	.loc 24 117 29
	movq	%rax, %rdi
	call	_ZNKSt19__shared_ptr_accessIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2ELb0ELb0EEptEv@PLT
	.loc 24 117 31 discriminator 1
	leaq	64(%rax), %rdx
	.loc 24 117 21 discriminator 1
	leaq	-48(%rbp), %rax
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow13MemoryManagerEEC1ERKS2_@PLT
	.loc 24 117 21 is_stmt 0 discriminator 2
	leaq	-48(%rbp), %rdx
	movq	-56(%rbp), %rax
	movq	%rdx, %rsi
	movq	%rax, %rdi
.LEHB6:
	call	_ZN5arrow6Buffer16SetMemoryManagerESt10shared_ptrINS_13MemoryManagerEE@PLT
.LEHE6:
	.loc 24 117 21 discriminator 3
	leaq	-48(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow13MemoryManagerEED1Ev@PLT
.LBE3790:
	.loc 24 118 3 is_stmt 1
	jmp	.L144
.L143:
.LBB3793:
	.loc 24 117 21 discriminator 5
	movq	%rax, %rbx
	leaq	-48(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow13MemoryManagerEED1Ev@PLT
	.loc 24 118 3 discriminator 1
	movq	-56(%rbp), %rax
	movq	%rax, %rdi
	call	_ZN5arrow6BufferD1Ev@PLT
	movq	%rbx, %rax
	movq	%rax, %rdi
.LEHB7:
	call	_Unwind_Resume@PLT
.LEHE7:
.L144:
.LBE3793:
	.loc 24 118 3 is_stmt 0
	movq	-8(%rbp), %rbx
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6115:
	.section	.gcc_except_table._ZN5arrow6BufferC2ESt10shared_ptrIS0_Ell,"aG",@progbits,_ZN5arrow6BufferC5ESt10shared_ptrIS0_Ell,comdat
.LLSDA6115:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE6115-.LLSDACSB6115
.LLSDACSB6115:
	.uleb128 .LEHB5-.LFB6115
	.uleb128 .LEHE5-.LEHB5
	.uleb128 0
	.uleb128 0
	.uleb128 .LEHB6-.LFB6115
	.uleb128 .LEHE6-.LEHB6
	.uleb128 .L143-.LFB6115
	.uleb128 0
	.uleb128 .LEHB7-.LFB6115
	.uleb128 .LEHE7-.LEHB7
	.uleb128 0
	.uleb128 0
.LLSDACSE6115:
	.section	.text._ZN5arrow6BufferC2ESt10shared_ptrIS0_Ell,"axG",@progbits,_ZN5arrow6BufferC5ESt10shared_ptrIS0_Ell,comdat
	.size	_ZN5arrow6BufferC2ESt10shared_ptrIS0_Ell, .-_ZN5arrow6BufferC2ESt10shared_ptrIS0_Ell
	.weak	_ZN5arrow6BufferC1ESt10shared_ptrIS0_Ell
	.set	_ZN5arrow6BufferC1ESt10shared_ptrIS0_Ell,_ZN5arrow6BufferC2ESt10shared_ptrIS0_Ell
	.section	.text._ZNK5arrow6Buffer4dataEv,"axG",@progbits,_ZNK5arrow6Buffer4dataEv,comdat
	.align 2
	.weak	_ZNK5arrow6Buffer4dataEv
	.type	_ZNK5arrow6Buffer4dataEv, @function
_ZNK5arrow6Buffer4dataEv:
.LFB6124:
	.loc 24 221 18 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 24 223 13
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNK5arrow6Buffer8CheckCPUEv@PLT
	.loc 24 225 12
	movq	-8(%rbp), %rax
	movzbl	9(%rax), %eax
	movzbl	%al, %eax
	.loc 24 225 40 discriminator 1
	testq	%rax, %rax
	je	.L146
	.loc 24 225 50 discriminator 2
	movq	-8(%rbp), %rax
	movq	16(%rax), %rax
	.loc 24 225 50 is_stmt 0 discriminator 4
	jmp	.L148
.L146:
	.loc 24 225 50 discriminator 3
	movl	$0, %eax
.L148:
	.loc 24 226 3 is_stmt 1
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6124:
	.size	_ZNK5arrow6Buffer4dataEv, .-_ZNK5arrow6Buffer4dataEv
	.section	.text._ZN5arrow6Buffer12mutable_dataEv,"axG",@progbits,_ZN5arrow6Buffer12mutable_dataEv,comdat
	.align 2
	.weak	_ZN5arrow6Buffer12mutable_dataEv
	.type	_ZN5arrow6Buffer12mutable_dataEv, @function
_ZN5arrow6Buffer12mutable_dataEv:
.LFB6127:
	.loc 24 251 12
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 24 253 13
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNK5arrow6Buffer8CheckCPUEv@PLT
	.loc 24 254 17
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNK5arrow6Buffer12CheckMutableEv@PLT
	.loc 24 256 12
	movq	-8(%rbp), %rax
	movzbl	9(%rax), %eax
	movzbl	%al, %eax
	.loc 24 256 12 is_stmt 0 discriminator 1
	testq	%rax, %rax
	je	.L150
	.loc 24 256 12 discriminator 2
	movq	-8(%rbp), %rax
	movzbl	8(%rax), %eax
	movzbl	%al, %eax
	.loc 24 256 12 discriminator 3
	testq	%rax, %rax
	je	.L150
	.loc 24 256 12 discriminator 4
	movl	$1, %eax
	jmp	.L151
.L150:
	.loc 24 256 12 discriminator 5
	movl	$0, %eax
.L151:
	.loc 24 256 12 discriminator 6
	movzbl	%al, %eax
	.loc 24 256 55 is_stmt 1 discriminator 6
	testq	%rax, %rax
	je	.L152
	.loc 24 257 57
	movq	-8(%rbp), %rax
	movq	16(%rax), %rax
	.loc 24 257 57 is_stmt 0 discriminator 2
	jmp	.L154
.L152:
	.loc 24 257 57 discriminator 1
	movl	$0, %eax
.L154:
	.loc 24 258 3 is_stmt 1
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6127:
	.size	_ZN5arrow6Buffer12mutable_dataEv, .-_ZN5arrow6Buffer12mutable_dataEv
	.section	.text._ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_,"axG",@progbits,_ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EEC5ERKS4_,comdat
	.align 2
	.weak	_ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_
	.type	_ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_, @function
_ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_:
.LFB6142:
	.loc 14 1609 7
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
.LBB3794:
	.loc 14 1609 7
	movq	-16(%rbp), %rax
	movq	(%rax), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, (%rax)
	movq	-8(%rbp), %rax
	addq	$8, %rax
	movq	-16(%rbp), %rdx
	addq	$8, %rdx
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1ERKS2_@PLT
.LBE3794:
	.loc 14 1609 7 is_stmt 0 discriminator 1
	nop
	.loc 14 1609 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6142:
	.size	_ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_, .-_ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_
	.weak	_ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EEC1ERKS4_
	.set	_ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EEC1ERKS4_,_ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_
	.section	.text._ZNSt10shared_ptrIN5arrow6BufferEEC2ERKS2_,"axG",@progbits,_ZNSt10shared_ptrIN5arrow6BufferEEC5ERKS2_,comdat
	.align 2
	.weak	_ZNSt10shared_ptrIN5arrow6BufferEEC2ERKS2_
	.type	_ZNSt10shared_ptrIN5arrow6BufferEEC2ERKS2_, @function
_ZNSt10shared_ptrIN5arrow6BufferEEC2ERKS2_:
.LFB6144:
	.loc 19 203 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
.LBB3795:
	.loc 19 203 7
	movq	-8(%rbp), %rax
	movq	-16(%rbp), %rdx
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt12__shared_ptrIN5arrow6BufferELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_@PLT
.LBE3795:
	.loc 19 203 7 is_stmt 0 discriminator 1
	nop
	.loc 19 203 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6144:
	.size	_ZNSt10shared_ptrIN5arrow6BufferEEC2ERKS2_, .-_ZNSt10shared_ptrIN5arrow6BufferEEC2ERKS2_
	.weak	_ZNSt10shared_ptrIN5arrow6BufferEEC1ERKS2_
	.set	_ZNSt10shared_ptrIN5arrow6BufferEEC1ERKS2_,_ZNSt10shared_ptrIN5arrow6BufferEEC2ERKS2_
	.section	.text._ZNSt12__shared_ptrIN5arrow6Device9SyncEventELN9__gnu_cxx12_Lock_policyE2EED2Ev,"axG",@progbits,_ZNSt12__shared_ptrIN5arrow6Device9SyncEventELN9__gnu_cxx12_Lock_policyE2EED5Ev,comdat
	.align 2
	.weak	_ZNSt12__shared_ptrIN5arrow6Device9SyncEventELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.type	_ZNSt12__shared_ptrIN5arrow6Device9SyncEventELN9__gnu_cxx12_Lock_policyE2EED2Ev, @function
_ZNSt12__shared_ptrIN5arrow6Device9SyncEventELN9__gnu_cxx12_Lock_policyE2EED2Ev:
.LFB6149:
	.loc 14 1611 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3796:
	.loc 14 1611 7
	movq	-8(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rdi
	call	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EED1Ev@PLT
.LBE3796:
	.loc 14 1611 7 is_stmt 0 discriminator 1
	nop
	.loc 14 1611 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6149:
	.size	_ZNSt12__shared_ptrIN5arrow6Device9SyncEventELN9__gnu_cxx12_Lock_policyE2EED2Ev, .-_ZNSt12__shared_ptrIN5arrow6Device9SyncEventELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.weak	_ZNSt12__shared_ptrIN5arrow6Device9SyncEventELN9__gnu_cxx12_Lock_policyE2EED1Ev
	.set	_ZNSt12__shared_ptrIN5arrow6Device9SyncEventELN9__gnu_cxx12_Lock_policyE2EED1Ev,_ZNSt12__shared_ptrIN5arrow6Device9SyncEventELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.section	.text._ZNSt10shared_ptrIN5arrow6Device9SyncEventEED2Ev,"axG",@progbits,_ZNSt10shared_ptrIN5arrow6Device9SyncEventEED5Ev,comdat
	.align 2
	.weak	_ZNSt10shared_ptrIN5arrow6Device9SyncEventEED2Ev
	.type	_ZNSt10shared_ptrIN5arrow6Device9SyncEventEED2Ev, @function
_ZNSt10shared_ptrIN5arrow6Device9SyncEventEED2Ev:
.LFB6151:
	.loc 19 175 11 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3797:
	.loc 19 175 11
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12__shared_ptrIN5arrow6Device9SyncEventELN9__gnu_cxx12_Lock_policyE2EED2Ev@PLT
.LBE3797:
	.loc 19 175 11 is_stmt 0 discriminator 1
	nop
	.loc 19 175 11
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6151:
	.size	_ZNSt10shared_ptrIN5arrow6Device9SyncEventEED2Ev, .-_ZNSt10shared_ptrIN5arrow6Device9SyncEventEED2Ev
	.weak	_ZNSt10shared_ptrIN5arrow6Device9SyncEventEED1Ev
	.set	_ZNSt10shared_ptrIN5arrow6Device9SyncEventEED1Ev,_ZNSt10shared_ptrIN5arrow6Device9SyncEventEED2Ev
	.section	.text._ZNK5arrow6Buffer17device_sync_eventEv,"axG",@progbits,_ZNK5arrow6Buffer17device_sync_eventEv,comdat
	.align 2
	.weak	_ZNK5arrow6Buffer17device_sync_eventEv
	.type	_ZNK5arrow6Buffer17device_sync_eventEv, @function
_ZNK5arrow6Buffer17device_sync_eventEv:
.LFB6146:
	.loc 24 362 46 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	.loc 24 362 81
	movq	-8(%rbp), %rax
	movl	$0, %esi
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow6Device9SyncEventEEC1EDn@PLT
	.loc 24 362 90
	movq	-8(%rbp), %rax
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6146:
	.size	_ZNK5arrow6Buffer17device_sync_eventEv, .-_ZNK5arrow6Buffer17device_sync_eventEv
	.section	.text._ZN5arrow6Buffer16SetMemoryManagerESt10shared_ptrINS_13MemoryManagerEE,"axG",@progbits,_ZN5arrow6Buffer16SetMemoryManagerESt10shared_ptrINS_13MemoryManagerEE,comdat
	.align 2
	.weak	_ZN5arrow6Buffer16SetMemoryManagerESt10shared_ptrINS_13MemoryManagerEE
	.type	_ZN5arrow6Buffer16SetMemoryManagerESt10shared_ptrINS_13MemoryManagerEE, @function
_ZN5arrow6Buffer16SetMemoryManagerESt10shared_ptrINS_13MemoryManagerEE:
.LFB6153:
	.loc 24 385 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$32, %rsp
	movq	%rdi, -24(%rbp)
	movq	%rsi, -32(%rbp)
	movq	-32(%rbp), %rax
	movq	%rax, -8(%rbp)
.LBB3798:
.LBB3799:
	.loc 11 139 74
	movq	-8(%rbp), %rax
.LBE3799:
.LBE3798:
	.loc 24 386 35 discriminator 1
	movq	-24(%rbp), %rdx
	addq	$64, %rdx
	movq	%rax, %rsi
	movq	%rdx, %rdi
	call	_ZNSt10shared_ptrIN5arrow13MemoryManagerEEaSEOS2_@PLT
	.loc 24 387 15
	movq	-24(%rbp), %rax
	addq	$64, %rax
	.loc 24 387 38
	movq	%rax, %rdi
	call	_ZNKSt19__shared_ptr_accessIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2ELb0ELb0EEptEv@PLT
	.loc 24 387 38 is_stmt 0 discriminator 1
	movq	%rax, %rdi
	call	_ZNK5arrow13MemoryManager6is_cpuEv@PLT
	.loc 24 387 13 is_stmt 1 discriminator 2
	movq	-24(%rbp), %rdx
	movb	%al, 9(%rdx)
	.loc 24 388 20
	movq	-24(%rbp), %rax
	addq	$64, %rax
	.loc 24 388 43
	movq	%rax, %rdi
	call	_ZNKSt19__shared_ptr_accessIN5arrow13MemoryManagerELN9__gnu_cxx12_Lock_policyE2ELb0ELb0EEptEv@PLT
	.loc 24 388 43 is_stmt 0 discriminator 1
	movq	%rax, %rdi
	call	_ZNK5arrow13MemoryManager6deviceEv@PLT
	.loc 24 388 45 is_stmt 1 discriminator 2
	movq	%rax, %rdi
	call	_ZNKSt19__shared_ptr_accessIN5arrow6DeviceELN9__gnu_cxx12_Lock_policyE2ELb0ELb0EEptEv@PLT
	.loc 24 388 58 discriminator 3
	movq	(%rax), %rdx
	addq	$56, %rdx
	movq	(%rdx), %rdx
	movq	%rax, %rdi
	call	*%rdx
.LVL2:
	.loc 24 388 18 discriminator 4
	movq	-24(%rbp), %rdx
	movb	%al, 40(%rdx)
	.loc 24 389 3
	nop
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6153:
	.size	_ZN5arrow6Buffer16SetMemoryManagerESt10shared_ptrINS_13MemoryManagerEE, .-_ZN5arrow6Buffer16SetMemoryManagerESt10shared_ptrINS_13MemoryManagerEE
	.text
	.type	_ZN5arrowL11SliceBufferESt10shared_ptrINS_6BufferEEll, @function
_ZN5arrowL11SliceBufferESt10shared_ptrINS_6BufferEEll:
.LFB6154:
	.loc 24 401 73
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$48, %rsp
	movq	%rdi, -24(%rbp)
	movq	%rsi, -32(%rbp)
	movq	%rdx, -40(%rbp)
	movq	%rcx, -48(%rbp)
	movq	-32(%rbp), %rax
	movq	%rax, -8(%rbp)
.LBB3800:
.LBB3801:
	.loc 11 139 74
	movq	-8(%rbp), %rsi
.LBE3801:
.LBE3800:
	.loc 24 402 68 discriminator 1
	movq	-24(%rbp), %rax
	leaq	-48(%rbp), %rcx
	leaq	-40(%rbp), %rdx
	movq	%rax, %rdi
	call	_ZSt11make_sharedIN5arrow6BufferEJSt10shared_ptrIS1_ERKlS5_EES2_IT_EDpOT0_@PLT
	.loc 24 403 1
	movq	-24(%rbp), %rax
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6154:
	.size	_ZN5arrowL11SliceBufferESt10shared_ptrINS_6BufferEEll, .-_ZN5arrowL11SliceBufferESt10shared_ptrINS_6BufferEEll
	.section	.rodata
	.align 32
	.type	_ZN5arrow8bit_utilL13kBytePopcountE, @object
	.size	_ZN5arrow8bit_utilL13kBytePopcountE, 256
_ZN5arrow8bit_utilL13kBytePopcountE:
	.base64	"AAEBAgECAgMBAgIDAgMDBAECAgMCAwMEAgMDBAMEBAUBAgIDAgMDBAIDAwQDBAQFAgMDBAMEBAUDBAQFBAUFBgECAgMCAwMEAgMDBAMEBAUCAwMEAwQEBQMEBAUEBQUGAgMDBAMEBAUDBAQFBAUFBgMEBAUEBQUGBAUFBgUGBgcBAgIDAgMDBAIDAwQDBAQFAgMDBAMEBAUDBAQFBAUFBgIDAwQDBAQFAwQEBQQFBQYDBAQFBAUFBgQFBQYFBgYHAgMDBAMEBAUDBAQFBAUFBgMEBAUEBQUGBAUFBgUGBgcDBAQFBAUFBgQFBQYFBgYHBAUFBgUGBgcFBgYHBgcH"
	.ascii	"\b"
	.section	.text._ZN5arrow8bit_util12BytesForBitsEl,"axG",@progbits,_ZN5arrow8bit_util12BytesForBitsEl,comdat
	.weak	_ZN5arrow8bit_util12BytesForBitsEl
	.type	_ZN5arrow8bit_util12BytesForBitsEl, @function
_ZN5arrow8bit_util12BytesForBitsEl:
.LFB6185:
	.file 25 "/home/ndrandal/encultured-workspace/trees/chart-fill-history-regions-computed-by-k/ENC-1897-krn-data/build/_deps/arrow-src/cpp/src/arrow/util/bit_util.h"
	.loc 25 82 46
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	.loc 25 84 16
	movq	-8(%rbp), %rax
	sarq	$3, %rax
	movq	%rax, %rdx
	.loc 25 84 31
	movq	-8(%rbp), %rax
	andl	$7, %eax
	.loc 25 84 36
	testq	%rax, %rax
	setne	%al
	movzbl	%al, %eax
	.loc 25 84 40
	addq	%rdx, %rax
	.loc 25 85 1
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6185:
	.size	_ZN5arrow8bit_util12BytesForBitsEl, .-_ZN5arrow8bit_util12BytesForBitsEl
	.section	.rodata
	.align 8
	.type	_ZN5arrow8bit_utilL8kBitmaskE, @object
	.size	_ZN5arrow8bit_utilL8kBitmaskE, 8
_ZN5arrow8bit_utilL8kBitmaskE:
	.base64	"AQIECBAgQIA="
	.align 8
	.type	_ZN5arrow8bit_utilL15kFlippedBitmaskE, @object
	.size	_ZN5arrow8bit_utilL15kFlippedBitmaskE, 8
_ZN5arrow8bit_utilL15kFlippedBitmaskE:
	.base64	"/v379+/fv38="
	.align 8
	.type	_ZN5arrow8bit_utilL17kPrecedingBitmaskE, @object
	.size	_ZN5arrow8bit_utilL17kPrecedingBitmaskE, 8
_ZN5arrow8bit_utilL17kPrecedingBitmaskE:
	.base64	"AAEDBw8fP38="
	.align 8
	.type	_ZN5arrow8bit_utilL25kPrecedingWrappingBitmaskE, @object
	.size	_ZN5arrow8bit_utilL25kPrecedingWrappingBitmaskE, 8
_ZN5arrow8bit_utilL25kPrecedingWrappingBitmaskE:
	.base64	"/wEDBw8fP38="
	.align 8
	.type	_ZN5arrow8bit_utilL16kTrailingBitmaskE, @object
	.size	_ZN5arrow8bit_utilL16kTrailingBitmaskE, 8
_ZN5arrow8bit_utilL16kTrailingBitmaskE:
	.base64	"//78+PDgwIA="
	.align 8
	.type	_ZN5arrowL17kUnknownNullCountE, @object
	.size	_ZN5arrowL17kUnknownNullCountE, 8
_ZN5arrowL17kUnknownNullCountE:
	.quad	-1
	.section	.text._ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EE12_Vector_implD2Ev,"axG",@progbits,_ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EE12_Vector_implD5Ev,comdat
	.align 2
	.weak	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EE12_Vector_implD2Ev
	.type	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EE12_Vector_implD2Ev, @function
_ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EE12_Vector_implD2Ev:
.LFB6224:
	.loc 20 139 14
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -24(%rbp)
	movq	-24(%rbp), %rax
	movq	%rax, -8(%rbp)
.LBB3802:
.LBB3803:
.LBB3804:
	.loc 9 189 39
	nop
.LBE3804:
.LBE3803:
.LBE3802:
	.loc 20 139 14 discriminator 1
	nop
	.loc 20 139 14 is_stmt 0
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6224:
	.size	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EE12_Vector_implD2Ev, .-_ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EE12_Vector_implD2Ev
	.weak	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EE12_Vector_implD1Ev
	.set	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EE12_Vector_implD1Ev,_ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EE12_Vector_implD2Ev
	.section	.text._ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EEC2Ev,"axG",@progbits,_ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EEC5Ev,comdat
	.align 2
	.weak	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EEC2Ev
	.type	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EEC2Ev, @function
_ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EEC2Ev:
.LFB6226:
	.loc 20 321 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3805:
	.loc 20 321 7
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EE12_Vector_implC1EvQ26is_default_constructible_vIN9__gnu_cxx14__alloc_traitsIT0_NS9_10value_typeEE6rebindIT_E5otherEE@PLT
.LBE3805:
	.loc 20 321 7 is_stmt 0 discriminator 1
	nop
	.loc 20 321 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6226:
	.size	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EEC2Ev, .-_ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EEC2Ev
	.weak	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EEC1Ev
	.set	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EEC1Ev,_ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EEC2Ev
	.section	.text._ZNSt6vectorISt10shared_ptrIN5arrow6BufferEESaIS3_EEC2Ev,"axG",@progbits,_ZNSt6vectorISt10shared_ptrIN5arrow6BufferEESaIS3_EEC5Ev,comdat
	.align 2
	.weak	_ZNSt6vectorISt10shared_ptrIN5arrow6BufferEESaIS3_EEC2Ev
	.type	_ZNSt6vectorISt10shared_ptrIN5arrow6BufferEESaIS3_EEC2Ev, @function
_ZNSt6vectorISt10shared_ptrIN5arrow6BufferEESaIS3_EEC2Ev:
.LFB6228:
	.loc 20 551 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3806:
	.loc 20 551 7
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow6BufferEESaIS3_EEC2Ev@PLT
.LBE3806:
	.loc 20 551 7 is_stmt 0 discriminator 1
	nop
	.loc 20 551 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6228:
	.size	_ZNSt6vectorISt10shared_ptrIN5arrow6BufferEESaIS3_EEC2Ev, .-_ZNSt6vectorISt10shared_ptrIN5arrow6BufferEESaIS3_EEC2Ev
	.weak	_ZNSt6vectorISt10shared_ptrIN5arrow6BufferEESaIS3_EEC1Ev
	.set	_ZNSt6vectorISt10shared_ptrIN5arrow6BufferEESaIS3_EEC1Ev,_ZNSt6vectorISt10shared_ptrIN5arrow6BufferEESaIS3_EEC2Ev
	.section	.text._ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EE12_Vector_implD2Ev,"axG",@progbits,_ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EE12_Vector_implD5Ev,comdat
	.align 2
	.weak	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EE12_Vector_implD2Ev
	.type	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EE12_Vector_implD2Ev, @function
_ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EE12_Vector_implD2Ev:
.LFB6234:
	.loc 20 139 14 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -24(%rbp)
	movq	-24(%rbp), %rax
	movq	%rax, -8(%rbp)
.LBB3807:
.LBB3808:
.LBB3809:
	.loc 9 189 39
	nop
.LBE3809:
.LBE3808:
.LBE3807:
	.loc 20 139 14 discriminator 1
	nop
	.loc 20 139 14 is_stmt 0
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6234:
	.size	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EE12_Vector_implD2Ev, .-_ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EE12_Vector_implD2Ev
	.weak	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EE12_Vector_implD1Ev
	.set	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EE12_Vector_implD1Ev,_ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EE12_Vector_implD2Ev
	.section	.text._ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC2Ev,"axG",@progbits,_ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC5Ev,comdat
	.align 2
	.weak	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC2Ev
	.type	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC2Ev, @function
_ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC2Ev:
.LFB6236:
	.loc 20 321 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3810:
	.loc 20 321 7
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EE12_Vector_implC1EvQ26is_default_constructible_vIN9__gnu_cxx14__alloc_traitsIT0_NS9_10value_typeEE6rebindIT_E5otherEE@PLT
.LBE3810:
	.loc 20 321 7 is_stmt 0 discriminator 1
	nop
	.loc 20 321 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6236:
	.size	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC2Ev, .-_ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC2Ev
	.weak	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC1Ev
	.set	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC1Ev,_ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC2Ev
	.section	.text._ZNSt6vectorISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC2Ev,"axG",@progbits,_ZNSt6vectorISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC5Ev,comdat
	.align 2
	.weak	_ZNSt6vectorISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC2Ev
	.type	_ZNSt6vectorISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC2Ev, @function
_ZNSt6vectorISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC2Ev:
.LFB6238:
	.loc 20 551 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3811:
	.loc 20 551 7
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12_Vector_baseISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC2Ev@PLT
.LBE3811:
	.loc 20 551 7 is_stmt 0 discriminator 1
	nop
	.loc 20 551 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6238:
	.size	_ZNSt6vectorISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC2Ev, .-_ZNSt6vectorISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC2Ev
	.weak	_ZNSt6vectorISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC1Ev
	.set	_ZNSt6vectorISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC1Ev,_ZNSt6vectorISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC2Ev
	.section	.text._ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EED2Ev,"axG",@progbits,_ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EED5Ev,comdat
	.align 2
	.weak	_ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.type	_ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EED2Ev, @function
_ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EED2Ev:
.LFB6242:
	.loc 14 1611 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3812:
	.loc 14 1611 7
	movq	-8(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rdi
	call	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EED1Ev@PLT
.LBE3812:
	.loc 14 1611 7 is_stmt 0 discriminator 1
	nop
	.loc 14 1611 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6242:
	.size	_ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EED2Ev, .-_ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.weak	_ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EED1Ev
	.set	_ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EED1Ev,_ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.section	.text._ZNSt10shared_ptrIN5arrow9ArrayDataEED2Ev,"axG",@progbits,_ZNSt10shared_ptrIN5arrow9ArrayDataEED5Ev,comdat
	.align 2
	.weak	_ZNSt10shared_ptrIN5arrow9ArrayDataEED2Ev
	.type	_ZNSt10shared_ptrIN5arrow9ArrayDataEED2Ev, @function
_ZNSt10shared_ptrIN5arrow9ArrayDataEED2Ev:
.LFB6244:
	.loc 19 175 11 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3813:
	.loc 19 175 11
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EED2Ev@PLT
.LBE3813:
	.loc 19 175 11 is_stmt 0 discriminator 1
	nop
	.loc 19 175 11
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6244:
	.size	_ZNSt10shared_ptrIN5arrow9ArrayDataEED2Ev, .-_ZNSt10shared_ptrIN5arrow9ArrayDataEED2Ev
	.weak	_ZNSt10shared_ptrIN5arrow9ArrayDataEED1Ev
	.set	_ZNSt10shared_ptrIN5arrow9ArrayDataEED1Ev,_ZNSt10shared_ptrIN5arrow9ArrayDataEED2Ev
	.section	.text._ZNSt12__shared_ptrIN5arrow15ArrayStatisticsELN9__gnu_cxx12_Lock_policyE2EED2Ev,"axG",@progbits,_ZNSt12__shared_ptrIN5arrow15ArrayStatisticsELN9__gnu_cxx12_Lock_policyE2EED5Ev,comdat
	.align 2
	.weak	_ZNSt12__shared_ptrIN5arrow15ArrayStatisticsELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.type	_ZNSt12__shared_ptrIN5arrow15ArrayStatisticsELN9__gnu_cxx12_Lock_policyE2EED2Ev, @function
_ZNSt12__shared_ptrIN5arrow15ArrayStatisticsELN9__gnu_cxx12_Lock_policyE2EED2Ev:
.LFB6248:
	.loc 14 1611 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3814:
	.loc 14 1611 7
	movq	-8(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rdi
	call	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EED1Ev@PLT
.LBE3814:
	.loc 14 1611 7 is_stmt 0 discriminator 1
	nop
	.loc 14 1611 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6248:
	.size	_ZNSt12__shared_ptrIN5arrow15ArrayStatisticsELN9__gnu_cxx12_Lock_policyE2EED2Ev, .-_ZNSt12__shared_ptrIN5arrow15ArrayStatisticsELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.weak	_ZNSt12__shared_ptrIN5arrow15ArrayStatisticsELN9__gnu_cxx12_Lock_policyE2EED1Ev
	.set	_ZNSt12__shared_ptrIN5arrow15ArrayStatisticsELN9__gnu_cxx12_Lock_policyE2EED1Ev,_ZNSt12__shared_ptrIN5arrow15ArrayStatisticsELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.section	.text._ZNSt10shared_ptrIN5arrow15ArrayStatisticsEED2Ev,"axG",@progbits,_ZNSt10shared_ptrIN5arrow15ArrayStatisticsEED5Ev,comdat
	.align 2
	.weak	_ZNSt10shared_ptrIN5arrow15ArrayStatisticsEED2Ev
	.type	_ZNSt10shared_ptrIN5arrow15ArrayStatisticsEED2Ev, @function
_ZNSt10shared_ptrIN5arrow15ArrayStatisticsEED2Ev:
.LFB6250:
	.loc 19 175 11 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3815:
	.loc 19 175 11
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12__shared_ptrIN5arrow15ArrayStatisticsELN9__gnu_cxx12_Lock_policyE2EED2Ev@PLT
.LBE3815:
	.loc 19 175 11 is_stmt 0 discriminator 1
	nop
	.loc 19 175 11
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6250:
	.size	_ZNSt10shared_ptrIN5arrow15ArrayStatisticsEED2Ev, .-_ZNSt10shared_ptrIN5arrow15ArrayStatisticsEED2Ev
	.weak	_ZNSt10shared_ptrIN5arrow15ArrayStatisticsEED1Ev
	.set	_ZNSt10shared_ptrIN5arrow15ArrayStatisticsEED1Ev,_ZNSt10shared_ptrIN5arrow15ArrayStatisticsEED2Ev
	.section	.text._ZN5arrow9ArrayDataC2ESt10shared_ptrINS_8DataTypeEElll,"axG",@progbits,_ZN5arrow9ArrayDataC5ESt10shared_ptrINS_8DataTypeEElll,comdat
	.align 2
	.weak	_ZN5arrow9ArrayDataC2ESt10shared_ptrINS_8DataTypeEElll
	.type	_ZN5arrow9ArrayDataC2ESt10shared_ptrINS_8DataTypeEElll, @function
_ZN5arrow9ArrayDataC2ESt10shared_ptrINS_8DataTypeEElll:
.LFB6252:
	.file 26 "/home/ndrandal/encultured-workspace/trees/chart-fill-history-regions-computed-by-k/ENC-1897-krn-data/build/_deps/arrow-src/cpp/src/arrow/array/data.h"
	.loc 26 88 3 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$64, %rsp
	movq	%rdi, -24(%rbp)
	movq	%rsi, -32(%rbp)
	movq	%rdx, -40(%rbp)
	movq	%rcx, -48(%rbp)
	movq	%r8, -56(%rbp)
.LBB3816:
	.loc 26 90 9
	movq	-24(%rbp), %rax
	movq	-32(%rbp), %rdx
	movq	%rdx, -8(%rbp)
.LBB3817:
.LBB3818:
	.loc 11 139 74
	movq	-8(%rbp), %rdx
.LBE3818:
.LBE3817:
	.loc 26 90 9 discriminator 1
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow8DataTypeEEC1EOS2_@PLT
	.loc 26 90 32 discriminator 2
	movq	-24(%rbp), %rax
	movq	-40(%rbp), %rdx
	movq	%rdx, 16(%rax)
	.loc 26 90 48 discriminator 2
	movq	-24(%rbp), %rax
	leaq	24(%rax), %rdx
	movq	-48(%rbp), %rax
	movq	%rax, %rsi
	movq	%rdx, %rdi
	call	_ZNSt6atomicIlEC1El@PLT
	.loc 26 90 72 discriminator 3
	movq	-24(%rbp), %rax
	movq	-56(%rbp), %rdx
	movq	%rdx, 32(%rax)
	.loc 26 90 85 discriminator 3
	movq	-24(%rbp), %rax
	addq	$40, %rax
	movq	%rax, %rdi
	call	_ZNSt6vectorISt10shared_ptrIN5arrow6BufferEESaIS3_EEC1Ev@PLT
	.loc 26 90 85 is_stmt 0 discriminator 4
	movq	-24(%rbp), %rax
	addq	$64, %rax
	movq	%rax, %rdi
	call	_ZNSt6vectorISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EEC1Ev@PLT
	.loc 26 90 85 discriminator 5
	movq	-24(%rbp), %rax
	addq	$88, %rax
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow9ArrayDataEEC1Ev@PLT
	.loc 26 90 85 discriminator 6
	movq	-24(%rbp), %rax
	addq	$104, %rax
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow15ArrayStatisticsEEC1Ev@PLT
.LBE3816:
	.loc 26 90 88 is_stmt 1 discriminator 7
	nop
	.loc 26 90 88 is_stmt 0
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6252:
	.size	_ZN5arrow9ArrayDataC2ESt10shared_ptrINS_8DataTypeEElll, .-_ZN5arrow9ArrayDataC2ESt10shared_ptrINS_8DataTypeEElll
	.weak	_ZN5arrow9ArrayDataC1ESt10shared_ptrINS_8DataTypeEElll
	.set	_ZN5arrow9ArrayDataC1ESt10shared_ptrINS_8DataTypeEElll,_ZN5arrow9ArrayDataC2ESt10shared_ptrINS_8DataTypeEElll
	.section	.text._ZN5arrow9ArrayDataD2Ev,"axG",@progbits,_ZN5arrow9ArrayDataD5Ev,comdat
	.align 2
	.weak	_ZN5arrow9ArrayDataD2Ev
	.type	_ZN5arrow9ArrayDataD2Ev, @function
_ZN5arrow9ArrayDataD2Ev:
.LFB6256:
	.loc 26 85 21 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3819:
	.loc 26 85 21
	movq	-8(%rbp), %rax
	addq	$104, %rax
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow15ArrayStatisticsEED1Ev@PLT
	.loc 26 85 21 is_stmt 0 discriminator 1
	movq	-8(%rbp), %rax
	addq	$88, %rax
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow9ArrayDataEED1Ev@PLT
	.loc 26 85 21 discriminator 2
	movq	-8(%rbp), %rax
	addq	$64, %rax
	movq	%rax, %rdi
	call	_ZNSt6vectorISt10shared_ptrIN5arrow9ArrayDataEESaIS3_EED1Ev@PLT
	.loc 26 85 21 discriminator 3
	movq	-8(%rbp), %rax
	addq	$40, %rax
	movq	%rax, %rdi
	call	_ZNSt6vectorISt10shared_ptrIN5arrow6BufferEESaIS3_EED1Ev@PLT
	.loc 26 85 21 discriminator 4
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow8DataTypeEED1Ev@PLT
.LBE3819:
	.loc 26 85 21 discriminator 5
	nop
	.loc 26 85 21
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6256:
	.size	_ZN5arrow9ArrayDataD2Ev, .-_ZN5arrow9ArrayDataD2Ev
	.weak	_ZN5arrow9ArrayDataD1Ev
	.set	_ZN5arrow9ArrayDataD1Ev,_ZN5arrow9ArrayDataD2Ev
	.section	.text._ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_,"axG",@progbits,_ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EEC5ERKS4_,comdat
	.align 2
	.weak	_ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_
	.type	_ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_, @function
_ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_:
.LFB6289:
	.loc 14 1609 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
.LBB3820:
	.loc 14 1609 7
	movq	-16(%rbp), %rax
	movq	(%rax), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, (%rax)
	movq	-8(%rbp), %rax
	addq	$8, %rax
	movq	-16(%rbp), %rdx
	addq	$8, %rdx
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1ERKS2_@PLT
.LBE3820:
	.loc 14 1609 7 is_stmt 0 discriminator 1
	nop
	.loc 14 1609 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6289:
	.size	_ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_, .-_ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_
	.weak	_ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EEC1ERKS4_
	.set	_ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EEC1ERKS4_,_ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_
	.section	.text._ZNSt10shared_ptrIN5arrow9ArrayDataEEC2ERKS2_,"axG",@progbits,_ZNSt10shared_ptrIN5arrow9ArrayDataEEC5ERKS2_,comdat
	.align 2
	.weak	_ZNSt10shared_ptrIN5arrow9ArrayDataEEC2ERKS2_
	.type	_ZNSt10shared_ptrIN5arrow9ArrayDataEEC2ERKS2_, @function
_ZNSt10shared_ptrIN5arrow9ArrayDataEEC2ERKS2_:
.LFB6291:
	.loc 19 203 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
.LBB3821:
	.loc 19 203 7
	movq	-8(%rbp), %rax
	movq	-16(%rbp), %rdx
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt12__shared_ptrIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_@PLT
.LBE3821:
	.loc 19 203 7 is_stmt 0 discriminator 1
	nop
	.loc 19 203 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6291:
	.size	_ZNSt10shared_ptrIN5arrow9ArrayDataEEC2ERKS2_, .-_ZNSt10shared_ptrIN5arrow9ArrayDataEEC2ERKS2_
	.weak	_ZNSt10shared_ptrIN5arrow9ArrayDataEEC1ERKS2_
	.set	_ZNSt10shared_ptrIN5arrow9ArrayDataEEC1ERKS2_,_ZNSt10shared_ptrIN5arrow9ArrayDataEEC2ERKS2_
	.section	.text._ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EE12_Vector_implD2Ev,"axG",@progbits,_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EE12_Vector_implD5Ev,comdat
	.align 2
	.weak	_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EE12_Vector_implD2Ev
	.type	_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EE12_Vector_implD2Ev, @function
_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EE12_Vector_implD2Ev:
.LFB6332:
	.loc 20 139 14 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -24(%rbp)
	movq	-24(%rbp), %rax
	movq	%rax, -8(%rbp)
.LBB3822:
.LBB3823:
.LBB3824:
	.loc 9 189 39
	nop
.LBE3824:
.LBE3823:
.LBE3822:
	.loc 20 139 14 discriminator 1
	nop
	.loc 20 139 14 is_stmt 0
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6332:
	.size	_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EE12_Vector_implD2Ev, .-_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EE12_Vector_implD2Ev
	.weak	_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EE12_Vector_implD1Ev
	.set	_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EE12_Vector_implD1Ev,_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EE12_Vector_implD2Ev
	.section	.text._ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC2Ev,"axG",@progbits,_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC5Ev,comdat
	.align 2
	.weak	_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC2Ev
	.type	_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC2Ev, @function
_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC2Ev:
.LFB6334:
	.loc 20 321 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3825:
	.loc 20 321 7
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EE12_Vector_implC1EvQ26is_default_constructible_vIN9__gnu_cxx14__alloc_traitsIT0_NS7_10value_typeEE6rebindIT_E5otherEE@PLT
.LBE3825:
	.loc 20 321 7 is_stmt 0 discriminator 1
	nop
	.loc 20 321 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6334:
	.size	_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC2Ev, .-_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC2Ev
	.weak	_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC1Ev
	.set	_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC1Ev,_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC2Ev
	.section	.text._ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC2Ev,"axG",@progbits,_ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC5Ev,comdat
	.align 2
	.weak	_ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC2Ev
	.type	_ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC2Ev, @function
_ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC2Ev:
.LFB6336:
	.loc 20 551 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3826:
	.loc 20 551 7
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC2Ev@PLT
.LBE3826:
	.loc 20 551 7 is_stmt 0 discriminator 1
	nop
	.loc 20 551 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6336:
	.size	_ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC2Ev, .-_ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC2Ev
	.weak	_ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC1Ev
	.set	_ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC1Ev,_ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC2Ev
	.section	.text._ZNK5arrow9ArraySpan9GetBufferEi,"axG",@progbits,_ZNK5arrow9ArraySpan9GetBufferEi,comdat
	.align 2
	.weak	_ZNK5arrow9ArraySpan9GetBufferEi
	.type	_ZNK5arrow9ArraySpan9GetBufferEi, @function
_ZNK5arrow9ArraySpan9GetBufferEi:
.LFB6356:
	.loc 26 627 27 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$48, %rsp
	movq	%rdi, -24(%rbp)
	movq	%rsi, -32(%rbp)
	movl	%edx, -36(%rbp)
	.loc 26 628 23
	movl	-36(%rbp), %eax
	movslq	%eax, %rdx
	movq	%rdx, %rax
	addq	%rax, %rax
	addq	%rdx, %rax
	salq	$3, %rax
	leaq	32(%rax), %rdx
	movq	-32(%rbp), %rax
	addq	%rdx, %rax
	movq	%rax, -8(%rbp)
	.loc 26 629 13
	movq	-8(%rbp), %rax
	movq	16(%rax), %rax
	.loc 26 629 5
	testq	%rax, %rax
	je	.L187
	.loc 26 630 19
	movq	-8(%rbp), %rax
	movq	16(%rax), %rdx
	movq	-24(%rbp), %rax
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow6BufferEEC1ERKS2_@PLT
	.loc 26 630 19 is_stmt 0 discriminator 1
	jmp	.L188
.L187:
	.loc 26 631 20 is_stmt 1
	movq	-8(%rbp), %rax
	movq	(%rax), %rax
	.loc 26 631 12
	testq	%rax, %rax
	je	.L189
	.loc 26 633 53
	movq	-8(%rbp), %rax
	leaq	8(%rax), %rdx
	.loc 26 633 43
	movq	-8(%rbp), %rcx
	.loc 26 633 57
	movq	-24(%rbp), %rax
	movq	%rcx, %rsi
	movq	%rax, %rdi
	call	_ZSt11make_sharedIN5arrow6BufferEJRKPhRKlEESt10shared_ptrIT_EDpOT0_@PLT
	.loc 26 633 57 is_stmt 0 discriminator 1
	jmp	.L188
.L189:
	.loc 26 635 14 is_stmt 1
	movq	-24(%rbp), %rax
	movl	$0, %esi
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow6BufferEEC1EDn@PLT
.L188:
	.loc 26 637 3
	movq	-24(%rbp), %rax
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6356:
	.size	_ZNK5arrow9ArraySpan9GetBufferEi, .-_ZNK5arrow9ArraySpan9GetBufferEi
	.section	.text._ZN5arrow9ArraySpan8SetSliceEll,"axG",@progbits,_ZN5arrow9ArraySpan8SetSliceEll,comdat
	.align 2
	.weak	_ZN5arrow9ArraySpan8SetSliceEll
	.type	_ZN5arrow9ArraySpan8SetSliceEll, @function
_ZN5arrow9ArraySpan8SetSliceEll:
.LFB6357:
	.loc 26 639 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$32, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	movq	%rdx, -24(%rbp)
	.loc 26 640 18
	movq	-8(%rbp), %rax
	movq	-16(%rbp), %rdx
	movq	%rdx, 24(%rax)
	.loc 26 641 18
	movq	-8(%rbp), %rax
	movq	-24(%rbp), %rdx
	movq	%rdx, 8(%rax)
	.loc 26 642 15
	movq	-8(%rbp), %rax
	movq	(%rax), %rax
	.loc 26 642 23
	movq	%rax, %rdi
	call	_ZNK5arrow8DataType2idEv@PLT
	.loc 26 642 26 discriminator 1
	testl	%eax, %eax
	sete	%al
	.loc 26 642 5 discriminator 1
	testb	%al, %al
	je	.L191
	.loc 26 643 32
	movq	-8(%rbp), %rax
	movq	8(%rax), %rdx
	.loc 26 643 24
	movq	-8(%rbp), %rax
	movq	%rdx, 16(%rax)
	.loc 26 649 3
	jmp	.L194
.L191:
	.loc 26 644 27
	movq	-8(%rbp), %rax
	movq	32(%rax), %rax
	.loc 26 644 12
	testq	%rax, %rax
	je	.L193
	.loc 26 645 24
	movq	-8(%rbp), %rax
	movq	$-1, 16(%rax)
	.loc 26 649 3
	jmp	.L194
.L193:
	.loc 26 647 24
	movq	-8(%rbp), %rax
	movq	$0, 16(%rax)
.L194:
	.loc 26 649 3
	nop
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6357:
	.size	_ZN5arrow9ArraySpan8SetSliceEll, .-_ZN5arrow9ArraySpan8SetSliceEll
	.section	.text._ZNK5arrow5Array6lengthEv,"axG",@progbits,_ZNK5arrow5Array6lengthEv,comdat
	.align 2
	.weak	_ZNK5arrow5Array6lengthEv
	.type	_ZNK5arrow5Array6lengthEv, @function
_ZNK5arrow5Array6lengthEv:
.LFB6540:
	.file 27 "/home/ndrandal/encultured-workspace/trees/chart-fill-history-regions-computed-by-k/ENC-1897-krn-data/build/_deps/arrow-src/cpp/src/arrow/array/array_base.h"
	.loc 27 86 11
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 27 86 35
	movq	-8(%rbp), %rax
	addq	$8, %rax
	.loc 27 86 40
	movq	%rax, %rdi
	call	_ZNKSt19__shared_ptr_accessIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2ELb0ELb0EEptEv@PLT
	.loc 27 86 42 discriminator 1
	movq	16(%rax), %rax
	.loc 27 86 50
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6540:
	.size	_ZNK5arrow5Array6lengthEv, .-_ZNK5arrow5Array6lengthEv
	.section	.text._ZNK5arrow5Array6offsetEv,"axG",@progbits,_ZNK5arrow5Array6offsetEv,comdat
	.align 2
	.weak	_ZNK5arrow5Array6offsetEv
	.type	_ZNK5arrow5Array6offsetEv, @function
_ZNK5arrow5Array6offsetEv:
.LFB6541:
	.loc 27 90 11
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 27 90 35
	movq	-8(%rbp), %rax
	addq	$8, %rax
	.loc 27 90 40
	movq	%rax, %rdi
	call	_ZNKSt19__shared_ptr_accessIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2ELb0ELb0EEptEv@PLT
	.loc 27 90 42 discriminator 1
	movq	32(%rax), %rax
	.loc 27 90 50
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6541:
	.size	_ZNK5arrow5Array6offsetEv, .-_ZNK5arrow5Array6offsetEv
	.section	.text._ZNK5arrow5Array4dataEv,"axG",@progbits,_ZNK5arrow5Array4dataEv,comdat
	.align 2
	.weak	_ZNK5arrow5Array4dataEv
	.type	_ZNK5arrow5Array4dataEv, @function
_ZNK5arrow5Array4dataEv:
.LFB6546:
	.loc 27 209 37
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	.loc 27 209 59
	movq	-8(%rbp), %rax
	addq	$8, %rax
	.loc 27 209 66
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6546:
	.size	_ZNK5arrow5Array4dataEv, .-_ZNK5arrow5Array4dataEv
	.section	.text._ZN5arrow12is_primitiveENS_4Type4typeE,"axG",@progbits,_ZN5arrow12is_primitiveENS_4Type4typeE,comdat
	.weak	_ZN5arrow12is_primitiveENS_4Type4typeE
	.type	_ZN5arrow12is_primitiveENS_4Type4typeE, @function
_ZN5arrow12is_primitiveENS_4Type4typeE:
.LFB6645:
	.file 28 "/home/ndrandal/encultured-workspace/trees/chart-fill-history-regions-computed-by-k/ENC-1897-krn-data/build/_deps/arrow-src/cpp/src/arrow/type_traits.h"
	.loc 28 1150 49
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movl	%edi, -4(%rbp)
	.loc 28 1151 11
	movl	-4(%rbp), %eax
	.loc 28 1151 3
	cmpl	$37, %eax
	je	.L202
	cmpl	$37, %eax
	jg	.L207
	cmpl	$33, %eax
	je	.L202
	cmpl	$33, %eax
	jg	.L207
	cmpl	$12, %eax
	jg	.L204
	testl	%eax, %eax
	jg	.L202
	.loc 28 1175 7
	jmp	.L207
.L204:
	subl	$16, %eax
	.loc 28 1151 3
	cmpl	$6, %eax
	ja	.L207
.L202:
	.loc 28 1173 14
	movl	$1, %eax
	jmp	.L205
.L207:
	.loc 28 1175 7
	nop
	.loc 28 1177 10
	movl	$0, %eax
.L205:
	.loc 28 1178 1
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6645:
	.size	_ZN5arrow12is_primitiveENS_4Type4typeE, .-_ZN5arrow12is_primitiveENS_4Type4typeE
	.section	.text._ZN5arrow13is_dictionaryENS_4Type4typeE,"axG",@progbits,_ZN5arrow13is_dictionaryENS_4Type4typeE,comdat
	.weak	_ZN5arrow13is_dictionaryENS_4Type4typeE
	.type	_ZN5arrow13is_dictionaryENS_4Type4typeE, @function
_ZN5arrow13is_dictionaryENS_4Type4typeE:
.LFB6658:
	.loc 28 1375 50
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movl	%edi, -4(%rbp)
	.loc 28 1375 76
	cmpl	$29, -4(%rbp)
	sete	%al
	.loc 28 1375 88
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6658:
	.size	_ZN5arrow13is_dictionaryENS_4Type4typeE, .-_ZN5arrow13is_dictionaryENS_4Type4typeE
	.section	.text._ZN5arrow20is_fixed_size_binaryENS_4Type4typeE,"axG",@progbits,_ZN5arrow20is_fixed_size_binaryENS_4Type4typeE,comdat
	.weak	_ZN5arrow20is_fixed_size_binaryENS_4Type4typeE
	.type	_ZN5arrow20is_fixed_size_binaryENS_4Type4typeE, @function
_ZN5arrow20is_fixed_size_binaryENS_4Type4typeE:
.LFB6659:
	.loc 28 1382 57
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movl	%edi, -4(%rbp)
	.loc 28 1383 11
	movl	-4(%rbp), %eax
	.loc 28 1383 3
	cmpl	$44, %eax
	jg	.L215
	cmpl	$43, %eax
	jge	.L212
	cmpl	$15, %eax
	je	.L212
	cmpl	$15, %eax
	jl	.L215
	subl	$23, %eax
	cmpl	$1, %eax
	ja	.L215
.L212:
	.loc 28 1389 14
	movl	$1, %eax
	jmp	.L213
.L215:
	.loc 28 1391 7
	nop
	.loc 28 1393 10
	movl	$0, %eax
.L213:
	.loc 28 1394 1
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6659:
	.size	_ZN5arrow20is_fixed_size_binaryENS_4Type4typeE, .-_ZN5arrow20is_fixed_size_binaryENS_4Type4typeE
	.section	.text._ZN5arrow14is_fixed_widthENS_4Type4typeE,"axG",@progbits,_ZN5arrow14is_fixed_widthENS_4Type4typeE,comdat
	.weak	_ZN5arrow14is_fixed_widthENS_4Type4typeE
	.type	_ZN5arrow14is_fixed_widthENS_4Type4typeE, @function
_ZN5arrow14is_fixed_widthENS_4Type4typeE:
.LFB6660:
	.loc 28 1400 51
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movl	%edi, -4(%rbp)
	.loc 28 1401 22
	movl	-4(%rbp), %eax
	movl	%eax, %edi
	call	_ZN5arrow12is_primitiveENS_4Type4typeE@PLT
	.loc 28 1401 58 discriminator 1
	testb	%al, %al
	jne	.L217
	.loc 28 1401 48 discriminator 2
	movl	-4(%rbp), %eax
	movl	%eax, %edi
	call	_ZN5arrow13is_dictionaryENS_4Type4typeE@PLT
	.loc 28 1401 32 discriminator 3
	testb	%al, %al
	jne	.L217
	.loc 28 1401 81 discriminator 4
	movl	-4(%rbp), %eax
	movl	%eax, %edi
	call	_ZN5arrow20is_fixed_size_binaryENS_4Type4typeE@PLT
	.loc 28 1401 58 discriminator 5
	testb	%al, %al
	je	.L218
.L217:
	.loc 28 1401 58 is_stmt 0 discriminator 6
	movl	$1, %eax
	jmp	.L219
.L218:
	.loc 28 1401 58 discriminator 7
	movl	$0, %eax
.L219:
	.loc 28 1402 1 is_stmt 1
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6660:
	.size	_ZN5arrow14is_fixed_widthENS_4Type4typeE, .-_ZN5arrow14is_fixed_widthENS_4Type4typeE
	.section	.text._ZN5arrow9is_nestedENS_4Type4typeE,"axG",@progbits,_ZN5arrow9is_nestedENS_4Type4typeE,comdat
	.weak	_ZN5arrow9is_nestedENS_4Type4typeE
	.type	_ZN5arrow9is_nestedENS_4Type4typeE, @function
_ZN5arrow9is_nestedENS_4Type4typeE:
.LFB6666:
	.loc 28 1490 46
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movl	%edi, -4(%rbp)
	.loc 28 1491 11
	movl	-4(%rbp), %eax
	.loc 28 1491 3
	cmpl	$42, %eax
	jg	.L227
	cmpl	$41, %eax
	jge	.L223
	cmpl	$38, %eax
	je	.L223
	cmpl	$38, %eax
	jg	.L227
	cmpl	$36, %eax
	je	.L223
	cmpl	$36, %eax
	jg	.L227
	cmpl	$32, %eax
	je	.L223
	cmpl	$32, %eax
	jg	.L227
	cmpl	$28, %eax
	jg	.L224
	cmpl	$25, %eax
	jge	.L223
	.loc 28 1504 7
	jmp	.L227
.L224:
	.loc 28 1491 3
	cmpl	$30, %eax
	jne	.L227
.L223:
	.loc 28 1502 14
	movl	$1, %eax
	jmp	.L225
.L227:
	.loc 28 1504 7
	nop
	.loc 28 1506 10
	movl	$0, %eax
.L225:
	.loc 28 1507 1
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6666:
	.size	_ZN5arrow9is_nestedENS_4Type4typeE, .-_ZN5arrow9is_nestedENS_4Type4typeE
	.section	.text._ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EED2Ev,"axG",@progbits,_ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EED5Ev,comdat
	.align 2
	.weak	_ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.type	_ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EED2Ev, @function
_ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EED2Ev:
.LFB6953:
	.loc 14 1611 7
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3827:
	.loc 14 1611 7
	movq	-8(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rdi
	call	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EED1Ev@PLT
.LBE3827:
	.loc 14 1611 7 is_stmt 0 discriminator 1
	nop
	.loc 14 1611 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6953:
	.size	_ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EED2Ev, .-_ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.weak	_ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EED1Ev
	.set	_ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EED1Ev,_ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.section	.text._ZNSt10shared_ptrIN5arrow6ScalarEED2Ev,"axG",@progbits,_ZNSt10shared_ptrIN5arrow6ScalarEED5Ev,comdat
	.align 2
	.weak	_ZNSt10shared_ptrIN5arrow6ScalarEED2Ev
	.type	_ZNSt10shared_ptrIN5arrow6ScalarEED2Ev, @function
_ZNSt10shared_ptrIN5arrow6ScalarEED2Ev:
.LFB6955:
	.loc 19 175 11 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3828:
	.loc 19 175 11
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EED2Ev@PLT
.LBE3828:
	.loc 19 175 11 is_stmt 0 discriminator 1
	nop
	.loc 19 175 11
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE6955:
	.size	_ZNSt10shared_ptrIN5arrow6ScalarEED2Ev, .-_ZNSt10shared_ptrIN5arrow6ScalarEED2Ev
	.weak	_ZNSt10shared_ptrIN5arrow6ScalarEED1Ev
	.set	_ZNSt10shared_ptrIN5arrow6ScalarEED1Ev,_ZNSt10shared_ptrIN5arrow6ScalarEED2Ev
	.section	.rodata
	.align 8
	.type	_ZN5arrow8internalL23kScalarScratchSpaceSizeE, @object
	.size	_ZN5arrow8internalL23kScalarScratchSpaceSizeE, 8
_ZN5arrow8internalL23kScalarScratchSpaceSizeE:
	.quad	16
	.section	.text._ZNSt12__shared_ptrIN5arrow5ArrayELN9__gnu_cxx12_Lock_policyE2EED2Ev,"axG",@progbits,_ZNSt12__shared_ptrIN5arrow5ArrayELN9__gnu_cxx12_Lock_policyE2EED5Ev,comdat
	.align 2
	.weak	_ZNSt12__shared_ptrIN5arrow5ArrayELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.type	_ZNSt12__shared_ptrIN5arrow5ArrayELN9__gnu_cxx12_Lock_policyE2EED2Ev, @function
_ZNSt12__shared_ptrIN5arrow5ArrayELN9__gnu_cxx12_Lock_policyE2EED2Ev:
.LFB7201:
	.loc 14 1611 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3829:
	.loc 14 1611 7
	movq	-8(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rdi
	call	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EED1Ev@PLT
.LBE3829:
	.loc 14 1611 7 is_stmt 0 discriminator 1
	nop
	.loc 14 1611 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7201:
	.size	_ZNSt12__shared_ptrIN5arrow5ArrayELN9__gnu_cxx12_Lock_policyE2EED2Ev, .-_ZNSt12__shared_ptrIN5arrow5ArrayELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.weak	_ZNSt12__shared_ptrIN5arrow5ArrayELN9__gnu_cxx12_Lock_policyE2EED1Ev
	.set	_ZNSt12__shared_ptrIN5arrow5ArrayELN9__gnu_cxx12_Lock_policyE2EED1Ev,_ZNSt12__shared_ptrIN5arrow5ArrayELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.section	.text._ZNSt10shared_ptrIN5arrow5ArrayEED2Ev,"axG",@progbits,_ZNSt10shared_ptrIN5arrow5ArrayEED5Ev,comdat
	.align 2
	.weak	_ZNSt10shared_ptrIN5arrow5ArrayEED2Ev
	.type	_ZNSt10shared_ptrIN5arrow5ArrayEED2Ev, @function
_ZNSt10shared_ptrIN5arrow5ArrayEED2Ev:
.LFB7203:
	.loc 19 175 11 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3830:
	.loc 19 175 11
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12__shared_ptrIN5arrow5ArrayELN9__gnu_cxx12_Lock_policyE2EED2Ev@PLT
.LBE3830:
	.loc 19 175 11 is_stmt 0 discriminator 1
	nop
	.loc 19 175 11
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7203:
	.size	_ZNSt10shared_ptrIN5arrow5ArrayEED2Ev, .-_ZNSt10shared_ptrIN5arrow5ArrayEED2Ev
	.weak	_ZNSt10shared_ptrIN5arrow5ArrayEED1Ev
	.set	_ZNSt10shared_ptrIN5arrow5ArrayEED1Ev,_ZNSt10shared_ptrIN5arrow5ArrayEED2Ev
	.section	.text._ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_,"axG",@progbits,_ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EEC5ERKS4_,comdat
	.align 2
	.weak	_ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_
	.type	_ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_, @function
_ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_:
.LFB7283:
	.loc 14 1609 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
.LBB3831:
	.loc 14 1609 7
	movq	-16(%rbp), %rax
	movq	(%rax), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, (%rax)
	movq	-8(%rbp), %rax
	addq	$8, %rax
	movq	-16(%rbp), %rdx
	addq	$8, %rdx
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EEC1ERKS2_@PLT
.LBE3831:
	.loc 14 1609 7 is_stmt 0 discriminator 1
	nop
	.loc 14 1609 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7283:
	.size	_ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_, .-_ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_
	.weak	_ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EEC1ERKS4_
	.set	_ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EEC1ERKS4_,_ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_
	.section	.text._ZNSt10shared_ptrIN5arrow6ScalarEEC2ERKS2_,"axG",@progbits,_ZNSt10shared_ptrIN5arrow6ScalarEEC5ERKS2_,comdat
	.align 2
	.weak	_ZNSt10shared_ptrIN5arrow6ScalarEEC2ERKS2_
	.type	_ZNSt10shared_ptrIN5arrow6ScalarEEC2ERKS2_, @function
_ZNSt10shared_ptrIN5arrow6ScalarEEC2ERKS2_:
.LFB7285:
	.loc 19 203 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
.LBB3832:
	.loc 19 203 7
	movq	-8(%rbp), %rax
	movq	-16(%rbp), %rdx
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EEC2ERKS4_@PLT
.LBE3832:
	.loc 19 203 7 is_stmt 0 discriminator 1
	nop
	.loc 19 203 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7285:
	.size	_ZNSt10shared_ptrIN5arrow6ScalarEEC2ERKS2_, .-_ZNSt10shared_ptrIN5arrow6ScalarEEC2ERKS2_
	.weak	_ZNSt10shared_ptrIN5arrow6ScalarEEC1ERKS2_
	.set	_ZNSt10shared_ptrIN5arrow6ScalarEEC1ERKS2_,_ZNSt10shared_ptrIN5arrow6ScalarEEC2ERKS2_
	.section	.text._ZNSt8__detail9__variant15_Copy_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev,"axG",@progbits,_ZNSt8__detail9__variant15_Copy_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED5Ev,comdat
	.align 2
	.weak	_ZNSt8__detail9__variant15_Copy_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev
	.type	_ZNSt8__detail9__variant15_Copy_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev, @function
_ZNSt8__detail9__variant15_Copy_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev:
.LFB7306:
	.loc 16 592 12 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3833:
	.loc 16 592 12
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt8__detail9__variant16_Variant_storageILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev@PLT
.LBE3833:
	.loc 16 592 12 is_stmt 0 discriminator 1
	nop
	.loc 16 592 12
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7306:
	.size	_ZNSt8__detail9__variant15_Copy_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev, .-_ZNSt8__detail9__variant15_Copy_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev
	.weak	_ZNSt8__detail9__variant15_Copy_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED1Ev
	.set	_ZNSt8__detail9__variant15_Copy_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED1Ev,_ZNSt8__detail9__variant15_Copy_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev
	.section	.text._ZNSt8__detail9__variant15_Move_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev,"axG",@progbits,_ZNSt8__detail9__variant15_Move_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED5Ev,comdat
	.align 2
	.weak	_ZNSt8__detail9__variant15_Move_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev
	.type	_ZNSt8__detail9__variant15_Move_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev, @function
_ZNSt8__detail9__variant15_Move_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev:
.LFB7308:
	.loc 16 629 12 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3834:
	.loc 16 629 12
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt8__detail9__variant15_Copy_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev@PLT
.LBE3834:
	.loc 16 629 12 is_stmt 0 discriminator 1
	nop
	.loc 16 629 12
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7308:
	.size	_ZNSt8__detail9__variant15_Move_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev, .-_ZNSt8__detail9__variant15_Move_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev
	.weak	_ZNSt8__detail9__variant15_Move_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED1Ev
	.set	_ZNSt8__detail9__variant15_Move_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED1Ev,_ZNSt8__detail9__variant15_Move_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev
	.section	.text._ZNSt8__detail9__variant17_Copy_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev,"axG",@progbits,_ZNSt8__detail9__variant17_Copy_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED5Ev,comdat
	.align 2
	.weak	_ZNSt8__detail9__variant17_Copy_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev
	.type	_ZNSt8__detail9__variant17_Copy_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev, @function
_ZNSt8__detail9__variant17_Copy_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev:
.LFB7310:
	.loc 16 667 12 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3835:
	.loc 16 667 12
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt8__detail9__variant15_Move_ctor_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev@PLT
.LBE3835:
	.loc 16 667 12 is_stmt 0 discriminator 1
	nop
	.loc 16 667 12
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7310:
	.size	_ZNSt8__detail9__variant17_Copy_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev, .-_ZNSt8__detail9__variant17_Copy_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev
	.weak	_ZNSt8__detail9__variant17_Copy_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED1Ev
	.set	_ZNSt8__detail9__variant17_Copy_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED1Ev,_ZNSt8__detail9__variant17_Copy_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev
	.section	.text._ZNSt8__detail9__variant17_Move_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev,"axG",@progbits,_ZNSt8__detail9__variant17_Move_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED5Ev,comdat
	.align 2
	.weak	_ZNSt8__detail9__variant17_Move_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev
	.type	_ZNSt8__detail9__variant17_Move_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev, @function
_ZNSt8__detail9__variant17_Move_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev:
.LFB7312:
	.loc 16 719 12 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3836:
	.loc 16 719 12
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt8__detail9__variant17_Copy_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev@PLT
.LBE3836:
	.loc 16 719 12 is_stmt 0 discriminator 1
	nop
	.loc 16 719 12
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7312:
	.size	_ZNSt8__detail9__variant17_Move_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev, .-_ZNSt8__detail9__variant17_Move_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev
	.weak	_ZNSt8__detail9__variant17_Move_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED1Ev
	.set	_ZNSt8__detail9__variant17_Move_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED1Ev,_ZNSt8__detail9__variant17_Move_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev
	.section	.text._ZNSt8__detail9__variant13_Variant_baseIJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev,"axG",@progbits,_ZNSt8__detail9__variant13_Variant_baseIJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED5Ev,comdat
	.align 2
	.weak	_ZNSt8__detail9__variant13_Variant_baseIJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev
	.type	_ZNSt8__detail9__variant13_Variant_baseIJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev, @function
_ZNSt8__detail9__variant13_Variant_baseIJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev:
.LFB7314:
	.loc 16 773 12 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3837:
	.loc 16 773 12
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt8__detail9__variant17_Move_assign_baseILb0EJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev@PLT
.LBE3837:
	.loc 16 773 12 is_stmt 0 discriminator 1
	nop
	.loc 16 773 12
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7314:
	.size	_ZNSt8__detail9__variant13_Variant_baseIJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev, .-_ZNSt8__detail9__variant13_Variant_baseIJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev
	.weak	_ZNSt8__detail9__variant13_Variant_baseIJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED1Ev
	.set	_ZNSt8__detail9__variant13_Variant_baseIJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED1Ev,_ZNSt8__detail9__variant13_Variant_baseIJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev
	.section	.text._ZNSt7variantIJN5arrow5Datum5EmptyESt10shared_ptrINS0_6ScalarEES3_INS0_9ArrayDataEES3_INS0_12ChunkedArrayEES3_INS0_11RecordBatchEES3_INS0_5TableEEEED2Ev,"axG",@progbits,_ZNSt7variantIJN5arrow5Datum5EmptyESt10shared_ptrINS0_6ScalarEES3_INS0_9ArrayDataEES3_INS0_12ChunkedArrayEES3_INS0_11RecordBatchEES3_INS0_5TableEEEED5Ev,comdat
	.align 2
	.weak	_ZNSt7variantIJN5arrow5Datum5EmptyESt10shared_ptrINS0_6ScalarEES3_INS0_9ArrayDataEES3_INS0_12ChunkedArrayEES3_INS0_11RecordBatchEES3_INS0_5TableEEEED2Ev
	.type	_ZNSt7variantIJN5arrow5Datum5EmptyESt10shared_ptrINS0_6ScalarEES3_INS0_9ArrayDataEES3_INS0_12ChunkedArrayEES3_INS0_11RecordBatchEES3_INS0_5TableEEEED2Ev, @function
_ZNSt7variantIJN5arrow5Datum5EmptyESt10shared_ptrINS0_6ScalarEES3_INS0_9ArrayDataEES3_INS0_12ChunkedArrayEES3_INS0_11RecordBatchEES3_INS0_5TableEEEED2Ev:
.LFB7316:
	.loc 16 1518 28 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3838:
	.loc 16 1518 28
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt8__detail9__variant13_Variant_baseIJN5arrow5Datum5EmptyESt10shared_ptrINS2_6ScalarEES5_INS2_9ArrayDataEES5_INS2_12ChunkedArrayEES5_INS2_11RecordBatchEES5_INS2_5TableEEEED2Ev@PLT
.LBE3838:
	.loc 16 1518 28 is_stmt 0 discriminator 1
	nop
	.loc 16 1518 28
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7316:
	.size	_ZNSt7variantIJN5arrow5Datum5EmptyESt10shared_ptrINS0_6ScalarEES3_INS0_9ArrayDataEES3_INS0_12ChunkedArrayEES3_INS0_11RecordBatchEES3_INS0_5TableEEEED2Ev, .-_ZNSt7variantIJN5arrow5Datum5EmptyESt10shared_ptrINS0_6ScalarEES3_INS0_9ArrayDataEES3_INS0_12ChunkedArrayEES3_INS0_11RecordBatchEES3_INS0_5TableEEEED2Ev
	.weak	_ZNSt7variantIJN5arrow5Datum5EmptyESt10shared_ptrINS0_6ScalarEES3_INS0_9ArrayDataEES3_INS0_12ChunkedArrayEES3_INS0_11RecordBatchEES3_INS0_5TableEEEED1Ev
	.set	_ZNSt7variantIJN5arrow5Datum5EmptyESt10shared_ptrINS0_6ScalarEES3_INS0_9ArrayDataEES3_INS0_12ChunkedArrayEES3_INS0_11RecordBatchEES3_INS0_5TableEEEED1Ev,_ZNSt7variantIJN5arrow5Datum5EmptyESt10shared_ptrINS0_6ScalarEES3_INS0_9ArrayDataEES3_INS0_12ChunkedArrayEES3_INS0_11RecordBatchEES3_INS0_5TableEEEED2Ev
	.section	.text._ZN5arrow5DatumC2ESt10shared_ptrINS_6ScalarEE,"axG",@progbits,_ZN5arrow5DatumC5ESt10shared_ptrINS_6ScalarEE,comdat
	.align 2
	.weak	_ZN5arrow5DatumC2ESt10shared_ptrINS_6ScalarEE
	.type	_ZN5arrow5DatumC2ESt10shared_ptrINS_6ScalarEE, @function
_ZN5arrow5DatumC2ESt10shared_ptrINS_6ScalarEE:
.LFB7318:
	.file 29 "/home/ndrandal/encultured-workspace/trees/chart-fill-history-regions-computed-by-k/ENC-1897-krn-data/build/_deps/arrow-src/cpp/src/arrow/datum.h"
	.loc 29 74 3 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$32, %rsp
	movq	%rdi, -24(%rbp)
	movq	%rsi, -32(%rbp)
.LBB3839:
	.loc 29 75 9
	movq	-24(%rbp), %rax
	movq	-32(%rbp), %rdx
	movq	%rdx, -8(%rbp)
.LBB3840:
.LBB3841:
	.loc 11 139 74
	movq	-8(%rbp), %rdx
.LBE3841:
.LBE3840:
	.loc 29 75 9 discriminator 1
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt7variantIJN5arrow5Datum5EmptyESt10shared_ptrINS0_6ScalarEES3_INS0_9ArrayDataEES3_INS0_12ChunkedArrayEES3_INS0_11RecordBatchEES3_INS0_5TableEEEEC1IS5_vvS5_vEEOT_@PLT
.LBE3839:
	.loc 29 75 34 discriminator 2
	nop
	.loc 29 75 34 is_stmt 0
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7318:
	.size	_ZN5arrow5DatumC2ESt10shared_ptrINS_6ScalarEE, .-_ZN5arrow5DatumC2ESt10shared_ptrINS_6ScalarEE
	.weak	_ZN5arrow5DatumC1ESt10shared_ptrINS_6ScalarEE
	.set	_ZN5arrow5DatumC1ESt10shared_ptrINS_6ScalarEE,_ZN5arrow5DatumC2ESt10shared_ptrINS_6ScalarEE
	.section	.text._ZN5arrow5DatumC2ESt10shared_ptrINS_9ArrayDataEE,"axG",@progbits,_ZN5arrow5DatumC5ESt10shared_ptrINS_9ArrayDataEE,comdat
	.align 2
	.weak	_ZN5arrow5DatumC2ESt10shared_ptrINS_9ArrayDataEE
	.type	_ZN5arrow5DatumC2ESt10shared_ptrINS_9ArrayDataEE, @function
_ZN5arrow5DatumC2ESt10shared_ptrINS_9ArrayDataEE:
.LFB7323:
	.loc 29 78 3 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$32, %rsp
	movq	%rdi, -24(%rbp)
	movq	%rsi, -32(%rbp)
.LBB3842:
	.loc 29 79 9
	movq	-24(%rbp), %rax
	movq	-32(%rbp), %rdx
	movq	%rdx, -8(%rbp)
.LBB3843:
.LBB3844:
	.loc 11 139 74
	movq	-8(%rbp), %rdx
.LBE3844:
.LBE3843:
	.loc 29 79 9 discriminator 1
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt7variantIJN5arrow5Datum5EmptyESt10shared_ptrINS0_6ScalarEES3_INS0_9ArrayDataEES3_INS0_12ChunkedArrayEES3_INS0_11RecordBatchEES3_INS0_5TableEEEEC1IS7_vvS7_vEEOT_@PLT
.LBE3842:
	.loc 29 79 34 discriminator 2
	nop
	.loc 29 79 34 is_stmt 0
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7323:
	.size	_ZN5arrow5DatumC2ESt10shared_ptrINS_9ArrayDataEE, .-_ZN5arrow5DatumC2ESt10shared_ptrINS_9ArrayDataEE
	.weak	_ZN5arrow5DatumC1ESt10shared_ptrINS_9ArrayDataEE
	.set	_ZN5arrow5DatumC1ESt10shared_ptrINS_9ArrayDataEE,_ZN5arrow5DatumC2ESt10shared_ptrINS_9ArrayDataEE
	.section	.text._ZNK5arrow5Datum4kindEv,"axG",@progbits,_ZNK5arrow5Datum4kindEv,comdat
	.align 2
	.weak	_ZNK5arrow5Datum4kindEv
	.type	_ZNK5arrow5Datum4kindEv, @function
_ZNK5arrow5Datum4kindEv:
.LFB7333:
	.loc 29 173 15 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 29 174 30
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNKSt7variantIJN5arrow5Datum5EmptyESt10shared_ptrINS0_6ScalarEES3_INS0_9ArrayDataEES3_INS0_12ChunkedArrayEES3_INS0_11RecordBatchEES3_INS0_5TableEEEE5indexEv@PLT
	.loc 29 174 5 discriminator 1
	cmpq	$5, %rax
	je	.L245
	cmpq	$5, %rax
	ja	.L246
	cmpq	$4, %rax
	je	.L247
	cmpq	$4, %rax
	ja	.L246
	cmpq	$3, %rax
	je	.L248
	cmpq	$3, %rax
	ja	.L246
	cmpq	$2, %rax
	je	.L249
	cmpq	$2, %rax
	ja	.L246
	testq	%rax, %rax
	je	.L250
	cmpq	$1, %rax
	je	.L251
	jmp	.L246
.L250:
	.loc 29 176 23
	movl	$0, %eax
	jmp	.L252
.L251:
	.loc 29 178 23
	movl	$1, %eax
	jmp	.L252
.L249:
	.loc 29 180 23
	movl	$2, %eax
	jmp	.L252
.L248:
	.loc 29 182 23
	movl	$3, %eax
	jmp	.L252
.L247:
	.loc 29 184 23
	movl	$4, %eax
	jmp	.L252
.L245:
	.loc 29 186 23
	movl	$5, %eax
	jmp	.L252
.L246:
	.loc 29 188 23
	movl	$0, %eax
.L252:
	.loc 29 190 3
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7333:
	.size	_ZNK5arrow5Datum4kindEv, .-_ZNK5arrow5Datum4kindEv
	.section	.text._ZNK5arrow5Datum5arrayEv,"axG",@progbits,_ZNK5arrow5Datum5arrayEv,comdat
	.align 2
	.weak	_ZNK5arrow5Datum5arrayEv
	.type	_ZNK5arrow5Datum5arrayEv, @function
_ZNK5arrow5Datum5arrayEv:
.LFB7334:
	.loc 29 196 37
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 29 197 55
	movq	-8(%rbp), %rax
	.loc 29 197 48
	movq	%rax, %rdi
	call	_ZSt3getISt10shared_ptrIN5arrow9ArrayDataEEJNS1_5Datum5EmptyES0_INS1_6ScalarEES3_S0_INS1_12ChunkedArrayEES0_INS1_11RecordBatchEES0_INS1_5TableEEEERKT_RKSt7variantIJDpT0_EE@PLT
	.loc 29 198 3
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7334:
	.size	_ZNK5arrow5Datum5arrayEv, .-_ZNK5arrow5Datum5arrayEv
	.section	.text._ZNK5arrow5Datum13chunked_arrayEv,"axG",@progbits,_ZNK5arrow5Datum13chunked_arrayEv,comdat
	.align 2
	.weak	_ZNK5arrow5Datum13chunked_arrayEv
	.type	_ZNK5arrow5Datum13chunked_arrayEv, @function
_ZNK5arrow5Datum13chunked_arrayEv:
.LFB7336:
	.loc 29 217 40
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 29 218 58
	movq	-8(%rbp), %rax
	.loc 29 218 51
	movq	%rax, %rdi
	call	_ZSt3getISt10shared_ptrIN5arrow12ChunkedArrayEEJNS1_5Datum5EmptyES0_INS1_6ScalarEES0_INS1_9ArrayDataEES3_S0_INS1_11RecordBatchEES0_INS1_5TableEEEERKT_RKSt7variantIJDpT0_EE@PLT
	.loc 29 219 3
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7336:
	.size	_ZNK5arrow5Datum13chunked_arrayEv, .-_ZNK5arrow5Datum13chunked_arrayEv
	.section	.text._ZNK5arrow5Datum6scalarEv,"axG",@progbits,_ZNK5arrow5Datum6scalarEv,comdat
	.align 2
	.weak	_ZNK5arrow5Datum6scalarEv
	.type	_ZNK5arrow5Datum6scalarEv, @function
_ZNK5arrow5Datum6scalarEv:
.LFB7339:
	.loc 29 235 34
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 29 236 52
	movq	-8(%rbp), %rax
	.loc 29 236 45
	movq	%rax, %rdi
	call	_ZSt3getISt10shared_ptrIN5arrow6ScalarEEJNS1_5Datum5EmptyES3_S0_INS1_9ArrayDataEES0_INS1_12ChunkedArrayEES0_INS1_11RecordBatchEES0_INS1_5TableEEEERKT_RKSt7variantIJDpT0_EE@PLT
	.loc 29 237 3
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7339:
	.size	_ZNK5arrow5Datum6scalarEv, .-_ZNK5arrow5Datum6scalarEv
	.section	.text._ZNK5arrow5Datum8is_arrayEv,"axG",@progbits,_ZNK5arrow5Datum8is_arrayEv,comdat
	.align 2
	.weak	_ZNK5arrow5Datum8is_arrayEv
	.type	_ZNK5arrow5Datum8is_arrayEv, @function
_ZNK5arrow5Datum8is_arrayEv:
.LFB7342:
	.loc 29 258 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 29 258 44
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNK5arrow5Datum4kindEv@PLT
	.loc 29 258 57 discriminator 1
	cmpl	$2, %eax
	sete	%al
	.loc 29 258 64
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7342:
	.size	_ZNK5arrow5Datum8is_arrayEv, .-_ZNK5arrow5Datum8is_arrayEv
	.section	.text._ZNK5arrow5Datum16is_chunked_arrayEv,"axG",@progbits,_ZNK5arrow5Datum16is_chunked_arrayEv,comdat
	.align 2
	.weak	_ZNK5arrow5Datum16is_chunked_arrayEv
	.type	_ZNK5arrow5Datum16is_chunked_arrayEv, @function
_ZNK5arrow5Datum16is_chunked_arrayEv:
.LFB7343:
	.loc 29 261 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 29 261 52
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNK5arrow5Datum4kindEv@PLT
	.loc 29 261 65 discriminator 1
	cmpl	$3, %eax
	sete	%al
	.loc 29 261 80
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7343:
	.size	_ZNK5arrow5Datum16is_chunked_arrayEv, .-_ZNK5arrow5Datum16is_chunked_arrayEv
	.section	.text._ZNK5arrow5Datum12is_arraylikeEv,"axG",@progbits,_ZNK5arrow5Datum12is_arraylikeEv,comdat
	.align 2
	.weak	_ZNK5arrow5Datum12is_arraylikeEv
	.type	_ZNK5arrow5Datum12is_arraylikeEv, @function
_ZNK5arrow5Datum12is_arraylikeEv:
.LFB7344:
	.loc 29 264 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 29 265 22
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNK5arrow5Datum4kindEv@PLT
	.loc 29 265 41 discriminator 1
	cmpl	$2, %eax
	je	.L264
	.loc 29 265 54 discriminator 2
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNK5arrow5Datum4kindEv@PLT
	.loc 29 265 41 discriminator 3
	cmpl	$3, %eax
	jne	.L265
.L264:
	.loc 29 265 41 is_stmt 0 discriminator 4
	movl	$1, %eax
	jmp	.L266
.L265:
	.loc 29 265 41 discriminator 5
	movl	$0, %eax
.L266:
	.loc 29 266 3 is_stmt 1
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7344:
	.size	_ZNK5arrow5Datum12is_arraylikeEv, .-_ZNK5arrow5Datum12is_arraylikeEv
	.section	.text._ZNK5arrow5Datum9is_scalarEv,"axG",@progbits,_ZNK5arrow5Datum9is_scalarEv,comdat
	.align 2
	.weak	_ZNK5arrow5Datum9is_scalarEv
	.type	_ZNK5arrow5Datum9is_scalarEv, @function
_ZNK5arrow5Datum9is_scalarEv:
.LFB7345:
	.loc 29 269 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 29 269 45
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNK5arrow5Datum4kindEv@PLT
	.loc 29 269 58 discriminator 1
	cmpl	$1, %eax
	sete	%al
	.loc 29 269 66
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7345:
	.size	_ZNK5arrow5Datum9is_scalarEv, .-_ZNK5arrow5Datum9is_scalarEv
	.section	.text._ZNK5arrow5DatumeqERKS0_,"axG",@progbits,_ZNK5arrow5DatumeqERKS0_,comdat
	.align 2
	.weak	_ZNK5arrow5DatumeqERKS0_
	.type	_ZNK5arrow5DatumeqERKS0_, @function
_ZNK5arrow5DatumeqERKS0_:
.LFB7347:
	.loc 29 304 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	.loc 29 304 60
	movq	-16(%rbp), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNK5arrow5Datum6EqualsERKS0_@PLT
	.loc 29 304 69
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7347:
	.size	_ZNK5arrow5DatumeqERKS0_, .-_ZNK5arrow5DatumeqERKS0_
	.section	.text._ZN5arrow7computeeqERKNS0_10ExpressionES3_,"axG",@progbits,_ZN5arrow7computeeqERKNS0_10ExpressionES3_,comdat
	.weak	_ZN5arrow7computeeqERKNS0_10ExpressionES3_
	.type	_ZN5arrow7computeeqERKNS0_10ExpressionES3_, @function
_ZN5arrow7computeeqERKNS0_10ExpressionES3_:
.LFB7430:
	.file 30 "/home/ndrandal/encultured-workspace/trees/chart-fill-history-regions-computed-by-k/ENC-1897-krn-data/build/_deps/arrow-src/cpp/src/arrow/compute/expression.h"
	.loc 30 142 66
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	.loc 30 142 83
	movq	-16(%rbp), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNK5arrow7compute10Expression6EqualsERKS1_@PLT
	.loc 30 142 88
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7430:
	.size	_ZN5arrow7computeeqERKNS0_10ExpressionES3_, .-_ZN5arrow7computeeqERKNS0_10ExpressionES3_
	.section	.text._ZN5arrow7computeneERKNS0_10ExpressionES3_,"axG",@progbits,_ZN5arrow7computeneERKNS0_10ExpressionES3_,comdat
	.weak	_ZN5arrow7computeneERKNS0_10ExpressionES3_
	.type	_ZN5arrow7computeneERKNS0_10ExpressionES3_, @function
_ZN5arrow7computeneERKNS0_10ExpressionES3_:
.LFB7431:
	.loc 30 143 66
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	.loc 30 143 84
	movq	-16(%rbp), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNK5arrow7compute10Expression6EqualsERKS1_@PLT
	.loc 30 143 86 discriminator 1
	xorl	$1, %eax
	.loc 30 143 89
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7431:
	.size	_ZN5arrow7computeneERKNS0_10ExpressionES3_, .-_ZN5arrow7computeneERKNS0_10ExpressionES3_
	.section	.text._ZNSt12__shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEELN9__gnu_cxx12_Lock_policyE2EED2Ev,"axG",@progbits,_ZNSt12__shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEELN9__gnu_cxx12_Lock_policyE2EED5Ev,comdat
	.align 2
	.weak	_ZNSt12__shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.type	_ZNSt12__shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEELN9__gnu_cxx12_Lock_policyE2EED2Ev, @function
_ZNSt12__shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEELN9__gnu_cxx12_Lock_policyE2EED2Ev:
.LFB7437:
	.loc 14 1611 7
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3845:
	.loc 14 1611 7
	movq	-8(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rdi
	call	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EED1Ev@PLT
.LBE3845:
	.loc 14 1611 7 is_stmt 0 discriminator 1
	nop
	.loc 14 1611 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7437:
	.size	_ZNSt12__shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEELN9__gnu_cxx12_Lock_policyE2EED2Ev, .-_ZNSt12__shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.weak	_ZNSt12__shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEELN9__gnu_cxx12_Lock_policyE2EED1Ev
	.set	_ZNSt12__shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEELN9__gnu_cxx12_Lock_policyE2EED1Ev,_ZNSt12__shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.section	.text._ZNSt10shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEEED2Ev,"axG",@progbits,_ZNSt10shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEEED5Ev,comdat
	.align 2
	.weak	_ZNSt10shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEEED2Ev
	.type	_ZNSt10shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEEED2Ev, @function
_ZNSt10shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEEED2Ev:
.LFB7439:
	.loc 19 175 11 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3846:
	.loc 19 175 11
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12__shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEELN9__gnu_cxx12_Lock_policyE2EED2Ev@PLT
.LBE3846:
	.loc 19 175 11 is_stmt 0 discriminator 1
	nop
	.loc 19 175 11
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7439:
	.size	_ZNSt10shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEEED2Ev, .-_ZNSt10shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEEED2Ev
	.weak	_ZNSt10shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEEED1Ev
	.set	_ZNSt10shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEEED1Ev,_ZNSt10shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEEED2Ev
	.section	.text._ZN5arrow7compute10ExpressionD2Ev,"axG",@progbits,_ZN5arrow7compute10ExpressionD5Ev,comdat
	.align 2
	.weak	_ZN5arrow7compute10ExpressionD2Ev
	.type	_ZN5arrow7compute10ExpressionD2Ev, @function
_ZN5arrow7compute10ExpressionD2Ev:
.LFB7441:
	.loc 30 45 20 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3847:
	.loc 30 45 20
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEEED1Ev@PLT
.LBE3847:
	.loc 30 45 20 is_stmt 0 discriminator 1
	nop
	.loc 30 45 20
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7441:
	.size	_ZN5arrow7compute10ExpressionD2Ev, .-_ZN5arrow7compute10ExpressionD2Ev
	.weak	_ZN5arrow7compute10ExpressionD1Ev
	.set	_ZN5arrow7compute10ExpressionD1Ev,_ZN5arrow7compute10ExpressionD2Ev
	.section	.rodata
	.align 8
	.type	_ZN5arrow7computeL21kDefaultExecChunksizeE, @object
	.size	_ZN5arrow7computeL21kDefaultExecChunksizeE, 8
_ZN5arrow7computeL21kDefaultExecChunksizeE:
	.quad	65535
	.section	.text._ZNK5arrow7compute11ExecContext11memory_poolEv,"axG",@progbits,_ZNK5arrow7compute11ExecContext11memory_poolEv,comdat
	.align 2
	.weak	_ZNK5arrow7compute11ExecContext11memory_poolEv
	.type	_ZNK5arrow7compute11ExecContext11memory_poolEv, @function
_ZNK5arrow7compute11ExecContext11memory_poolEv:
.LFB7444:
	.file 31 "/home/ndrandal/encultured-workspace/trees/chart-fill-history-regions-computed-by-k/ENC-1897-krn-data/build/_deps/arrow-src/cpp/src/arrow/compute/exec.h"
	.loc 31 62 15 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	.loc 31 62 44
	movq	-8(%rbp), %rax
	movq	(%rax), %rax
	.loc 31 62 51
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7444:
	.size	_ZNK5arrow7compute11ExecContext11memory_poolEv, .-_ZNK5arrow7compute11ExecContext11memory_poolEv
	.section	.text._ZNK5arrow7compute11ExecContext13func_registryEv,"axG",@progbits,_ZNK5arrow7compute11ExecContext13func_registryEv,comdat
	.align 2
	.weak	_ZNK5arrow7compute11ExecContext13func_registryEv
	.type	_ZNK5arrow7compute11ExecContext13func_registryEv, @function
_ZNK5arrow7compute11ExecContext13func_registryEv:
.LFB7446:
	.loc 31 72 21
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	.loc 31 72 52
	movq	-8(%rbp), %rax
	movq	16(%rax), %rax
	.loc 31 72 68
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7446:
	.size	_ZNK5arrow7compute11ExecContext13func_registryEv, .-_ZNK5arrow7compute11ExecContext13func_registryEv
	.section	.text._ZNK5arrow7compute11ExecContext14exec_chunksizeEv,"axG",@progbits,_ZNK5arrow7compute11ExecContext14exec_chunksizeEv,comdat
	.align 2
	.weak	_ZNK5arrow7compute11ExecContext14exec_chunksizeEv
	.type	_ZNK5arrow7compute11ExecContext14exec_chunksizeEv, @function
_ZNK5arrow7compute11ExecContext14exec_chunksizeEv:
.LFB7448:
	.loc 31 83 11
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	.loc 31 83 43
	movq	-8(%rbp), %rax
	movq	24(%rax), %rax
	.loc 31 83 60
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7448:
	.size	_ZNK5arrow7compute11ExecContext14exec_chunksizeEv, .-_ZNK5arrow7compute11ExecContext14exec_chunksizeEv
	.section	.text._ZNK5arrow7compute11ExecContext22preallocate_contiguousEv,"axG",@progbits,_ZNK5arrow7compute11ExecContext22preallocate_contiguousEv,comdat
	.align 2
	.weak	_ZNK5arrow7compute11ExecContext22preallocate_contiguousEv
	.type	_ZNK5arrow7compute11ExecContext22preallocate_contiguousEv, @function
_ZNK5arrow7compute11ExecContext22preallocate_contiguousEv:
.LFB7452:
	.loc 31 111 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	.loc 31 111 48
	movq	-8(%rbp), %rax
	movzbl	32(%rax), %eax
	.loc 31 111 73
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7452:
	.size	_ZNK5arrow7compute11ExecContext22preallocate_contiguousEv, .-_ZNK5arrow7compute11ExecContext22preallocate_contiguousEv
	.section	.rodata
	.align 8
	.type	_ZN5arrow7computeL17kUnsequencedIndexE, @object
	.size	_ZN5arrow7computeL17kUnsequencedIndexE, 8
_ZN5arrow7computeL17kUnsequencedIndexE:
	.quad	-1
	.section	.text._ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EE12_Vector_implD2Ev,"axG",@progbits,_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EE12_Vector_implD5Ev,comdat
	.align 2
	.weak	_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EE12_Vector_implD2Ev
	.type	_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EE12_Vector_implD2Ev, @function
_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EE12_Vector_implD2Ev:
.LFB7458:
	.loc 20 139 14
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -24(%rbp)
	movq	-24(%rbp), %rax
	movq	%rax, -8(%rbp)
.LBB3848:
.LBB3849:
.LBB3850:
	.loc 9 189 39
	nop
.LBE3850:
.LBE3849:
.LBE3848:
	.loc 20 139 14 discriminator 1
	nop
	.loc 20 139 14 is_stmt 0
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7458:
	.size	_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EE12_Vector_implD2Ev, .-_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EE12_Vector_implD2Ev
	.weak	_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EE12_Vector_implD1Ev
	.set	_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EE12_Vector_implD1Ev,_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EE12_Vector_implD2Ev
	.section	.text._ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC2EOS3_,"axG",@progbits,_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC5EOS3_,comdat
	.align 2
	.weak	_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC2EOS3_
	.type	_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC2EOS3_, @function
_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC2EOS3_:
.LFB7460:
	.loc 20 344 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
.LBB3851:
	.loc 20 344 7
	movq	-8(%rbp), %rax
	movq	-16(%rbp), %rdx
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EE12_Vector_implC1EOS4_@PLT
.LBE3851:
	.loc 20 344 7 is_stmt 0 discriminator 1
	nop
	.loc 20 344 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7460:
	.size	_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC2EOS3_, .-_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC2EOS3_
	.weak	_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC1EOS3_
	.set	_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC1EOS3_,_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC2EOS3_
	.section	.text._ZNSt6vectorIN5arrow5DatumESaIS1_EEC2EOS3_,"axG",@progbits,_ZNSt6vectorIN5arrow5DatumESaIS1_EEC5EOS3_,comdat
	.align 2
	.weak	_ZNSt6vectorIN5arrow5DatumESaIS1_EEC2EOS3_
	.type	_ZNSt6vectorIN5arrow5DatumESaIS1_EEC2EOS3_, @function
_ZNSt6vectorIN5arrow5DatumESaIS1_EEC2EOS3_:
.LFB7462:
	.loc 20 640 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
.LBB3852:
	.loc 20 640 7
	movq	-8(%rbp), %rax
	movq	-16(%rbp), %rdx
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC2EOS3_@PLT
.LBE3852:
	.loc 20 640 7 is_stmt 0 discriminator 1
	nop
	.loc 20 640 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7462:
	.size	_ZNSt6vectorIN5arrow5DatumESaIS1_EEC2EOS3_, .-_ZNSt6vectorIN5arrow5DatumESaIS1_EEC2EOS3_
	.weak	_ZNSt6vectorIN5arrow5DatumESaIS1_EEC1EOS3_
	.set	_ZNSt6vectorIN5arrow5DatumESaIS1_EEC1EOS3_,_ZNSt6vectorIN5arrow5DatumESaIS1_EEC2EOS3_
	.section	.text._ZNSt12__shared_ptrIN5arrow7compute15SelectionVectorELN9__gnu_cxx12_Lock_policyE2EED2Ev,"axG",@progbits,_ZNSt12__shared_ptrIN5arrow7compute15SelectionVectorELN9__gnu_cxx12_Lock_policyE2EED5Ev,comdat
	.align 2
	.weak	_ZNSt12__shared_ptrIN5arrow7compute15SelectionVectorELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.type	_ZNSt12__shared_ptrIN5arrow7compute15SelectionVectorELN9__gnu_cxx12_Lock_policyE2EED2Ev, @function
_ZNSt12__shared_ptrIN5arrow7compute15SelectionVectorELN9__gnu_cxx12_Lock_policyE2EED2Ev:
.LFB7466:
	.loc 14 1611 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3853:
	.loc 14 1611 7
	movq	-8(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rdi
	call	_ZNSt14__shared_countILN9__gnu_cxx12_Lock_policyE2EED1Ev@PLT
.LBE3853:
	.loc 14 1611 7 is_stmt 0 discriminator 1
	nop
	.loc 14 1611 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7466:
	.size	_ZNSt12__shared_ptrIN5arrow7compute15SelectionVectorELN9__gnu_cxx12_Lock_policyE2EED2Ev, .-_ZNSt12__shared_ptrIN5arrow7compute15SelectionVectorELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.weak	_ZNSt12__shared_ptrIN5arrow7compute15SelectionVectorELN9__gnu_cxx12_Lock_policyE2EED1Ev
	.set	_ZNSt12__shared_ptrIN5arrow7compute15SelectionVectorELN9__gnu_cxx12_Lock_policyE2EED1Ev,_ZNSt12__shared_ptrIN5arrow7compute15SelectionVectorELN9__gnu_cxx12_Lock_policyE2EED2Ev
	.section	.text._ZNSt10shared_ptrIN5arrow7compute15SelectionVectorEED2Ev,"axG",@progbits,_ZNSt10shared_ptrIN5arrow7compute15SelectionVectorEED5Ev,comdat
	.align 2
	.weak	_ZNSt10shared_ptrIN5arrow7compute15SelectionVectorEED2Ev
	.type	_ZNSt10shared_ptrIN5arrow7compute15SelectionVectorEED2Ev, @function
_ZNSt10shared_ptrIN5arrow7compute15SelectionVectorEED2Ev:
.LFB7468:
	.loc 19 175 11 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3854:
	.loc 19 175 11
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12__shared_ptrIN5arrow7compute15SelectionVectorELN9__gnu_cxx12_Lock_policyE2EED2Ev@PLT
.LBE3854:
	.loc 19 175 11 is_stmt 0 discriminator 1
	nop
	.loc 19 175 11
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7468:
	.size	_ZNSt10shared_ptrIN5arrow7compute15SelectionVectorEED2Ev, .-_ZNSt10shared_ptrIN5arrow7compute15SelectionVectorEED2Ev
	.weak	_ZNSt10shared_ptrIN5arrow7compute15SelectionVectorEED1Ev
	.set	_ZNSt10shared_ptrIN5arrow7compute15SelectionVectorEED1Ev,_ZNSt10shared_ptrIN5arrow7compute15SelectionVectorEED2Ev
	.section	.text._ZN5arrow7compute9ExecBatchC2ESt6vectorINS_5DatumESaIS3_EEl,"axG",@progbits,_ZN5arrow7compute9ExecBatchC5ESt6vectorINS_5DatumESaIS3_EEl,comdat
	.align 2
	.weak	_ZN5arrow7compute9ExecBatchC2ESt6vectorINS_5DatumESaIS3_EEl
	.type	_ZN5arrow7compute9ExecBatchC2ESt6vectorINS_5DatumESaIS3_EEl, @function
_ZN5arrow7compute9ExecBatchC2ESt6vectorINS_5DatumESaIS3_EEl:
.LFB7471:
	.loc 31 176 3 is_stmt 1
	.cfi_startproc
	.cfi_personality 0x9b,DW.ref.__gxx_personality_v0
	.cfi_lsda 0x1b,.LLSDA7471
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	pushq	%rbx
	subq	$56, %rsp
	.cfi_offset 3, -24
	movq	%rdi, -40(%rbp)
	movq	%rsi, -48(%rbp)
	movq	%rdx, -56(%rbp)
.LBB3855:
	.loc 31 177 9
	movq	-40(%rbp), %rax
	movq	-48(%rbp), %rdx
	movq	%rdx, -24(%rbp)
.LBB3856:
.LBB3857:
	.loc 11 139 74
	movq	-24(%rbp), %rdx
.LBE3857:
.LBE3856:
	.loc 31 177 9 discriminator 1
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt6vectorIN5arrow5DatumESaIS1_EEC1EOS3_@PLT
	.loc 31 177 49 discriminator 2
	movq	-40(%rbp), %rax
	addq	$24, %rax
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow7compute15SelectionVectorEEC1Ev@PLT
	.loc 31 177 49 is_stmt 0 discriminator 3
	movl	$1, %eax
	movb	%al, -25(%rbp)
	movq	-40(%rbp), %rax
	leaq	40(%rax), %rdx
	leaq	-25(%rbp), %rax
	movq	%rax, %rsi
	movq	%rdx, %rdi
.LEHB8:
	call	_ZN5arrow7compute7literalIbEENS0_10ExpressionEOT_@PLT
.LEHE8:
	.loc 31 177 36 is_stmt 1 discriminator 4
	movq	-40(%rbp), %rax
	movq	-56(%rbp), %rdx
	movq	%rdx, 56(%rax)
	.loc 31 177 49 discriminator 4
	movq	-40(%rbp), %rax
	movq	$-1, 64(%rax)
.LBE3855:
	.loc 31 177 52 discriminator 4
	jmp	.L296
.L295:
.LBB3858:
	.loc 31 177 52 is_stmt 0 discriminator 5
	movq	%rax, %rbx
	movq	-40(%rbp), %rax
	addq	$24, %rax
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow7compute15SelectionVectorEED1Ev@PLT
	.loc 31 177 52 discriminator 6
	movq	-40(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt6vectorIN5arrow5DatumESaIS1_EED1Ev@PLT
	movq	%rbx, %rax
	movq	%rax, %rdi
.LEHB9:
	call	_Unwind_Resume@PLT
.LEHE9:
.L296:
.LBE3858:
	.loc 31 177 52
	movq	-8(%rbp), %rbx
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7471:
	.section	.gcc_except_table._ZN5arrow7compute9ExecBatchC2ESt6vectorINS_5DatumESaIS3_EEl,"aG",@progbits,_ZN5arrow7compute9ExecBatchC5ESt6vectorINS_5DatumESaIS3_EEl,comdat
.LLSDA7471:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE7471-.LLSDACSB7471
.LLSDACSB7471:
	.uleb128 .LEHB8-.LFB7471
	.uleb128 .LEHE8-.LEHB8
	.uleb128 .L295-.LFB7471
	.uleb128 0
	.uleb128 .LEHB9-.LFB7471
	.uleb128 .LEHE9-.LEHB9
	.uleb128 0
	.uleb128 0
.LLSDACSE7471:
	.section	.text._ZN5arrow7compute9ExecBatchC2ESt6vectorINS_5DatumESaIS3_EEl,"axG",@progbits,_ZN5arrow7compute9ExecBatchC5ESt6vectorINS_5DatumESaIS3_EEl,comdat
	.size	_ZN5arrow7compute9ExecBatchC2ESt6vectorINS_5DatumESaIS3_EEl, .-_ZN5arrow7compute9ExecBatchC2ESt6vectorINS_5DatumESaIS3_EEl
	.weak	_ZN5arrow7compute9ExecBatchC1ESt6vectorINS_5DatumESaIS3_EEl
	.set	_ZN5arrow7compute9ExecBatchC1ESt6vectorINS_5DatumESaIS3_EEl,_ZN5arrow7compute9ExecBatchC2ESt6vectorINS_5DatumESaIS3_EEl
	.section	.text._ZNK5arrow7compute9ExecBatch10num_valuesEv,"axG",@progbits,_ZNK5arrow7compute9ExecBatch10num_valuesEv,comdat
	.align 2
	.weak	_ZNK5arrow7compute9ExecBatch10num_valuesEv
	.type	_ZNK5arrow7compute9ExecBatch10num_valuesEv, @function
_ZNK5arrow7compute9ExecBatch10num_valuesEv:
.LFB7474:
	.loc 31 245 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 31 245 63
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNKSt6vectorIN5arrow5DatumESaIS1_EE4sizeEv@PLT
	.loc 31 245 68
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7474:
	.size	_ZNK5arrow7compute9ExecBatch10num_valuesEv, .-_ZNK5arrow7compute9ExecBatch10num_valuesEv
	.section	.text._ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EE12_Vector_implD2Ev,"axG",@progbits,_ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EE12_Vector_implD5Ev,comdat
	.align 2
	.weak	_ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EE12_Vector_implD2Ev
	.type	_ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EE12_Vector_implD2Ev, @function
_ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EE12_Vector_implD2Ev:
.LFB7480:
	.loc 20 139 14
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -24(%rbp)
	movq	-24(%rbp), %rax
	movq	%rax, -8(%rbp)
.LBB3859:
.LBB3860:
.LBB3861:
	.loc 9 189 39
	nop
.LBE3861:
.LBE3860:
.LBE3859:
	.loc 20 139 14 discriminator 1
	nop
	.loc 20 139 14 is_stmt 0
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7480:
	.size	_ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EE12_Vector_implD2Ev, .-_ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EE12_Vector_implD2Ev
	.weak	_ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EE12_Vector_implD1Ev
	.set	_ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EE12_Vector_implD1Ev,_ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EE12_Vector_implD2Ev
	.section	.text._ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EEC2EOS3_,"axG",@progbits,_ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EEC5EOS3_,comdat
	.align 2
	.weak	_ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EEC2EOS3_
	.type	_ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EEC2EOS3_, @function
_ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EEC2EOS3_:
.LFB7503:
	.loc 20 344 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
.LBB3862:
	.loc 20 344 7
	movq	-8(%rbp), %rax
	movq	-16(%rbp), %rdx
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EE12_Vector_implC1EOS4_@PLT
.LBE3862:
	.loc 20 344 7 is_stmt 0 discriminator 1
	nop
	.loc 20 344 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7503:
	.size	_ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EEC2EOS3_, .-_ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EEC2EOS3_
	.weak	_ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EEC1EOS3_
	.set	_ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EEC1EOS3_,_ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EEC2EOS3_
	.section	.text._ZNSt6vectorIN5arrow10TypeHolderESaIS1_EEC2EOS3_,"axG",@progbits,_ZNSt6vectorIN5arrow10TypeHolderESaIS1_EEC5EOS3_,comdat
	.align 2
	.weak	_ZNSt6vectorIN5arrow10TypeHolderESaIS1_EEC2EOS3_
	.type	_ZNSt6vectorIN5arrow10TypeHolderESaIS1_EEC2EOS3_, @function
_ZNSt6vectorIN5arrow10TypeHolderESaIS1_EEC2EOS3_:
.LFB7505:
	.loc 20 640 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
.LBB3863:
	.loc 20 640 7
	movq	-8(%rbp), %rax
	movq	-16(%rbp), %rdx
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt12_Vector_baseIN5arrow10TypeHolderESaIS1_EEC2EOS3_@PLT
.LBE3863:
	.loc 20 640 7 is_stmt 0 discriminator 1
	nop
	.loc 20 640 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7505:
	.size	_ZNSt6vectorIN5arrow10TypeHolderESaIS1_EEC2EOS3_, .-_ZNSt6vectorIN5arrow10TypeHolderESaIS1_EEC2EOS3_
	.weak	_ZNSt6vectorIN5arrow10TypeHolderESaIS1_EEC1EOS3_
	.set	_ZNSt6vectorIN5arrow10TypeHolderESaIS1_EEC1EOS3_,_ZNSt6vectorIN5arrow10TypeHolderESaIS1_EEC2EOS3_
	.section	.text._ZN5arrow9ArraySpanC2Ev,"axG",@progbits,_ZN5arrow9ArraySpanC5Ev,comdat
	.align 2
	.weak	_ZN5arrow9ArraySpanC2Ev
	.type	_ZN5arrow9ArraySpanC2Ev, @function
_ZN5arrow9ArraySpanC2Ev:
.LFB7511:
	.loc 26 519 3 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3864:
	.loc 26 519 3
	movq	-8(%rbp), %rax
	movq	$0, (%rax)
	movq	-8(%rbp), %rax
	movq	$0, 8(%rax)
	movq	-8(%rbp), %rax
	movq	$-1, 16(%rax)
	movq	-8(%rbp), %rax
	movq	$0, 24(%rax)
	movq	-8(%rbp), %rax
	pxor	%xmm0, %xmm0
	movups	%xmm0, 32(%rax)
	movups	%xmm0, 48(%rax)
	movups	%xmm0, 64(%rax)
	movups	%xmm0, 80(%rax)
	movq	%xmm0, 96(%rax)
	movq	-8(%rbp), %rax
	addq	$104, %rax
	movq	%rax, %rdi
	call	_ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC1Ev@PLT
.LBE3864:
	.loc 26 519 3 is_stmt 0 discriminator 1
	nop
	.loc 26 519 3
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7511:
	.size	_ZN5arrow9ArraySpanC2Ev, .-_ZN5arrow9ArraySpanC2Ev
	.weak	_ZN5arrow9ArraySpanC1Ev
	.set	_ZN5arrow9ArraySpanC1Ev,_ZN5arrow9ArraySpanC2Ev
	.section	.text._ZN5arrow9ArraySpanD2Ev,"axG",@progbits,_ZN5arrow9ArraySpanD5Ev,comdat
	.align 2
	.weak	_ZN5arrow9ArraySpanD2Ev
	.type	_ZN5arrow9ArraySpanD2Ev, @function
_ZN5arrow9ArraySpanD2Ev:
.LFB7514:
	.loc 26 512 21 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3865:
	.loc 26 512 21
	movq	-8(%rbp), %rax
	addq	$104, %rax
	movq	%rax, %rdi
	call	_ZNSt6vectorIN5arrow9ArraySpanESaIS1_EED1Ev@PLT
.LBE3865:
	.loc 26 512 21 is_stmt 0 discriminator 1
	nop
	.loc 26 512 21
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7514:
	.size	_ZN5arrow9ArraySpanD2Ev, .-_ZN5arrow9ArraySpanD2Ev
	.weak	_ZN5arrow9ArraySpanD1Ev
	.set	_ZN5arrow9ArraySpanD1Ev,_ZN5arrow9ArraySpanD2Ev
	.section	.text._ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC2EOS3_,"axG",@progbits,_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC5EOS3_,comdat
	.align 2
	.weak	_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC2EOS3_
	.type	_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC2EOS3_, @function
_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC2EOS3_:
.LFB7523:
	.loc 20 344 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
.LBB3866:
	.loc 20 344 7
	movq	-8(%rbp), %rax
	movq	-16(%rbp), %rdx
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EE12_Vector_implC1EOS4_@PLT
.LBE3866:
	.loc 20 344 7 is_stmt 0 discriminator 1
	nop
	.loc 20 344 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7523:
	.size	_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC2EOS3_, .-_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC2EOS3_
	.weak	_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC1EOS3_
	.set	_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC1EOS3_,_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC2EOS3_
	.section	.text._ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC2EOS3_,"axG",@progbits,_ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC5EOS3_,comdat
	.align 2
	.weak	_ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC2EOS3_
	.type	_ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC2EOS3_, @function
_ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC2EOS3_:
.LFB7525:
	.loc 20 640 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
.LBB3867:
	.loc 20 640 7
	movq	-8(%rbp), %rax
	movq	-16(%rbp), %rdx
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt12_Vector_baseIN5arrow9ArraySpanESaIS1_EEC2EOS3_@PLT
.LBE3867:
	.loc 20 640 7 is_stmt 0 discriminator 1
	nop
	.loc 20 640 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7525:
	.size	_ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC2EOS3_, .-_ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC2EOS3_
	.weak	_ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC1EOS3_
	.set	_ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC1EOS3_,_ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC2EOS3_
	.section	.text._ZN5arrow9ArraySpanC2EOS0_,"axG",@progbits,_ZN5arrow9ArraySpanC5EOS0_,comdat
	.align 2
	.weak	_ZN5arrow9ArraySpanC2EOS0_
	.type	_ZN5arrow9ArraySpanC2EOS0_, @function
_ZN5arrow9ArraySpanC2EOS0_:
.LFB7527:
	.loc 26 512 21 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
.LBB3868:
	.loc 26 512 21
	movq	-16(%rbp), %rax
	movq	(%rax), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, (%rax)
	movq	-16(%rbp), %rax
	movq	8(%rax), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, 8(%rax)
	movq	-16(%rbp), %rax
	movq	16(%rax), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, 16(%rax)
	movq	-16(%rbp), %rax
	movq	24(%rax), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, 24(%rax)
	movq	-8(%rbp), %rax
	leaq	32(%rax), %rdx
	movl	$2, %ecx
	movq	-16(%rbp), %rax
	addq	$32, %rax
	jmp	.L307
.L308:
	.loc 26 512 21 is_stmt 0 discriminator 1
	movq	(%rax), %rsi
	movq	8(%rax), %rdi
	movq	%rsi, (%rdx)
	movq	%rdi, 8(%rdx)
	movq	16(%rax), %rsi
	movq	%rsi, 16(%rdx)
	subq	$1, %rcx
	addq	$24, %rdx
	addq	$24, %rax
.L307:
	.loc 26 512 21 discriminator 2
	testq	%rcx, %rcx
	jns	.L308
	.loc 26 512 21 discriminator 3
	movq	-8(%rbp), %rax
	addq	$104, %rax
	movq	-16(%rbp), %rdx
	addq	$104, %rdx
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt6vectorIN5arrow9ArraySpanESaIS1_EEC1EOS3_@PLT
.LBE3868:
	.loc 26 512 21 discriminator 4
	nop
	.loc 26 512 21
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7527:
	.size	_ZN5arrow9ArraySpanC2EOS0_, .-_ZN5arrow9ArraySpanC2EOS0_
	.weak	_ZN5arrow9ArraySpanC1EOS0_
	.set	_ZN5arrow9ArraySpanC1EOS0_,_ZN5arrow9ArraySpanC2EOS0_
	.section	.text._ZNK5arrow7compute9ExecValue8is_arrayEv,"axG",@progbits,_ZNK5arrow7compute9ExecValue8is_arrayEv,comdat
	.align 2
	.weak	_ZNK5arrow7compute9ExecValue8is_arrayEv
	.type	_ZNK5arrow7compute9ExecValue8is_arrayEv, @function
_ZNK5arrow7compute9ExecValue8is_arrayEv:
.LFB7536:
	.loc 31 297 8 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	.loc 31 297 40
	movq	-8(%rbp), %rax
	movq	128(%rax), %rax
	.loc 31 297 50
	testq	%rax, %rax
	sete	%al
	.loc 31 297 59
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7536:
	.size	_ZNK5arrow7compute9ExecValue8is_arrayEv, .-_ZNK5arrow7compute9ExecValue8is_arrayEv
	.section	.text._ZNK5arrow7compute9ExecValue9is_scalarEv,"axG",@progbits,_ZNK5arrow7compute9ExecValue9is_scalarEv,comdat
	.align 2
	.weak	_ZNK5arrow7compute9ExecValue9is_scalarEv
	.type	_ZNK5arrow7compute9ExecValue9is_scalarEv, @function
_ZNK5arrow7compute9ExecValue9is_scalarEv:
.LFB7537:
	.loc 31 298 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 31 298 50
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNK5arrow7compute9ExecValue8is_arrayEv@PLT
	.loc 31 298 51 discriminator 1
	xorl	$1, %eax
	.loc 31 298 54
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7537:
	.size	_ZNK5arrow7compute9ExecValue9is_scalarEv, .-_ZNK5arrow7compute9ExecValue9is_scalarEv
	.section	.text._ZN5arrow7compute9ExecValue8SetArrayERKNS_9ArrayDataE,"axG",@progbits,_ZN5arrow7compute9ExecValue8SetArrayERKNS_9ArrayDataE,comdat
	.align 2
	.weak	_ZN5arrow7compute9ExecValue8SetArrayERKNS_9ArrayDataE
	.type	_ZN5arrow7compute9ExecValue8SetArrayERKNS_9ArrayDataE, @function
_ZN5arrow7compute9ExecValue8SetArrayERKNS_9ArrayDataE:
.LFB7538:
	.loc 31 300 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	.loc 31 301 27
	movq	-8(%rbp), %rax
	movq	-16(%rbp), %rdx
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZN5arrow9ArraySpan10SetMembersERKNS_9ArrayDataE@PLT
	.loc 31 302 18
	movq	-8(%rbp), %rax
	movq	$0, 128(%rax)
	.loc 31 303 3
	nop
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7538:
	.size	_ZN5arrow7compute9ExecValue8SetArrayERKNS_9ArrayDataE, .-_ZN5arrow7compute9ExecValue8SetArrayERKNS_9ArrayDataE
	.section	.text._ZN5arrow7compute9ExecValue9SetScalarEPKNS_6ScalarE,"axG",@progbits,_ZN5arrow7compute9ExecValue9SetScalarEPKNS_6ScalarE,comdat
	.align 2
	.weak	_ZN5arrow7compute9ExecValue9SetScalarEPKNS_6ScalarE
	.type	_ZN5arrow7compute9ExecValue9SetScalarEPKNS_6ScalarE, @function
_ZN5arrow7compute9ExecValue9SetScalarEPKNS_6ScalarE:
.LFB7539:
	.loc 31 305 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	.loc 31 305 55
	movq	-8(%rbp), %rax
	movq	-16(%rbp), %rdx
	movq	%rdx, 128(%rax)
	.loc 31 305 65
	nop
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7539:
	.size	_ZN5arrow7compute9ExecValue9SetScalarEPKNS_6ScalarE, .-_ZN5arrow7compute9ExecValue9SetScalarEPKNS_6ScalarE
	.section	.text._ZNK5arrow7compute9ExecValue4typeEv,"axG",@progbits,_ZNK5arrow7compute9ExecValue4typeEv,comdat
	.align 2
	.weak	_ZNK5arrow7compute9ExecValue4typeEv
	.type	_ZNK5arrow7compute9ExecValue4typeEv, @function
_ZNK5arrow7compute9ExecValue4typeEv:
.LFB7542:
	.loc 31 322 19
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 31 323 23
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNK5arrow7compute9ExecValue8is_arrayEv@PLT
	.loc 31 323 5 discriminator 1
	testb	%al, %al
	je	.L316
	.loc 31 324 20
	movq	-8(%rbp), %rax
	movq	(%rax), %rax
	jmp	.L317
.L316:
	.loc 31 326 14
	movq	-8(%rbp), %rax
	movq	128(%rax), %rax
	.loc 31 326 30
	addq	$24, %rax
	movq	%rax, %rdi
	call	_ZNKSt12__shared_ptrIN5arrow8DataTypeELN9__gnu_cxx12_Lock_policyE2EE3getEv@PLT
	.loc 31 326 31 discriminator 1
	nop
.L317:
	.loc 31 328 3
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7542:
	.size	_ZNK5arrow7compute9ExecValue4typeEv, .-_ZNK5arrow7compute9ExecValue4typeEv
	.section	.text._ZN5arrow7compute10ExecResult18array_span_mutableEv,"axG",@progbits,_ZN5arrow7compute10ExecResult18array_span_mutableEv,comdat
	.align 2
	.weak	_ZN5arrow7compute10ExecResult18array_span_mutableEv
	.type	_ZN5arrow7compute10ExecResult18array_span_mutableEv, @function
_ZN5arrow7compute10ExecResult18array_span_mutableEv:
.LFB7549:
	.loc 31 352 14
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 31 352 71
	movq	-8(%rbp), %rax
	.loc 31 352 64
	movq	%rax, %rdi
	call	_ZSt3getIN5arrow9ArraySpanEJS1_St10shared_ptrINS0_9ArrayDataEEEERT_RSt7variantIJDpT0_EE@PLT
	.loc 31 352 79
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7549:
	.size	_ZN5arrow7compute10ExecResult18array_span_mutableEv, .-_ZN5arrow7compute10ExecResult18array_span_mutableEv
	.section	.text._ZNK5arrow7compute10ExecResult13is_array_spanEv,"axG",@progbits,_ZNK5arrow7compute10ExecResult13is_array_spanEv,comdat
	.align 2
	.weak	_ZNK5arrow7compute10ExecResult13is_array_spanEv
	.type	_ZNK5arrow7compute10ExecResult13is_array_spanEv, @function
_ZNK5arrow7compute10ExecResult13is_array_spanEv:
.LFB7550:
	.loc 31 354 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 31 354 56
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNKSt7variantIJN5arrow9ArraySpanESt10shared_ptrINS0_9ArrayDataEEEE5indexEv@PLT
	.loc 31 354 62 discriminator 1
	testq	%rax, %rax
	sete	%al
	.loc 31 354 65
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7550:
	.size	_ZNK5arrow7compute10ExecResult13is_array_spanEv, .-_ZNK5arrow7compute10ExecResult13is_array_spanEv
	.section	.text._ZNK5arrow7compute10ExecResult10array_dataEv,"axG",@progbits,_ZNK5arrow7compute10ExecResult10array_dataEv,comdat
	.align 2
	.weak	_ZNK5arrow7compute10ExecResult10array_dataEv
	.type	_ZNK5arrow7compute10ExecResult10array_dataEv, @function
_ZNK5arrow7compute10ExecResult10array_dataEv:
.LFB7551:
	.loc 31 356 37
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 31 357 55
	movq	-8(%rbp), %rax
	.loc 31 357 48
	movq	%rax, %rdi
	call	_ZSt3getISt10shared_ptrIN5arrow9ArrayDataEEJNS1_9ArraySpanES3_EERKT_RKSt7variantIJDpT0_EE@PLT
	.loc 31 358 3
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7551:
	.size	_ZNK5arrow7compute10ExecResult10array_dataEv, .-_ZNK5arrow7compute10ExecResult10array_dataEv
	.section	.text._ZNK5arrow7compute10ExecResult13is_array_dataEv,"axG",@progbits,_ZNK5arrow7compute10ExecResult13is_array_dataEv,comdat
	.align 2
	.weak	_ZNK5arrow7compute10ExecResult13is_array_dataEv
	.type	_ZNK5arrow7compute10ExecResult13is_array_dataEv, @function
_ZNK5arrow7compute10ExecResult13is_array_dataEv:
.LFB7553:
	.loc 31 363 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 31 363 56
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNKSt7variantIJN5arrow9ArraySpanESt10shared_ptrINS0_9ArrayDataEEEE5indexEv@PLT
	.loc 31 363 62 discriminator 1
	cmpq	$1, %rax
	sete	%al
	.loc 31 363 65
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7553:
	.size	_ZNK5arrow7compute10ExecResult13is_array_dataEv, .-_ZNK5arrow7compute10ExecResult13is_array_dataEv
	.section	.text._ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EE12_Vector_implD2Ev,"axG",@progbits,_ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EE12_Vector_implD5Ev,comdat
	.align 2
	.weak	_ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EE12_Vector_implD2Ev
	.type	_ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EE12_Vector_implD2Ev, @function
_ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EE12_Vector_implD2Ev:
.LFB7558:
	.loc 20 139 14
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -24(%rbp)
	movq	-24(%rbp), %rax
	movq	%rax, -8(%rbp)
.LBB3869:
.LBB3870:
.LBB3871:
	.loc 9 189 39
	nop
.LBE3871:
.LBE3870:
.LBE3869:
	.loc 20 139 14 discriminator 1
	nop
	.loc 20 139 14 is_stmt 0
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7558:
	.size	_ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EE12_Vector_implD2Ev, .-_ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EE12_Vector_implD2Ev
	.weak	_ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EE12_Vector_implD1Ev
	.set	_ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EE12_Vector_implD1Ev,_ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EE12_Vector_implD2Ev
	.section	.text._ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EEC2Ev,"axG",@progbits,_ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EEC5Ev,comdat
	.align 2
	.weak	_ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EEC2Ev
	.type	_ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EEC2Ev, @function
_ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EEC2Ev:
.LFB7571:
	.loc 20 321 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3872:
	.loc 20 321 7
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EE12_Vector_implC1EvQ26is_default_constructible_vIN9__gnu_cxx14__alloc_traitsIT0_NS8_10value_typeEE6rebindIT_E5otherEE@PLT
.LBE3872:
	.loc 20 321 7 is_stmt 0 discriminator 1
	nop
	.loc 20 321 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7571:
	.size	_ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EEC2Ev, .-_ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EEC2Ev
	.weak	_ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EEC1Ev
	.set	_ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EEC1Ev,_ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EEC2Ev
	.section	.text._ZNSt6vectorIN5arrow7compute9ExecValueESaIS2_EEC2Ev,"axG",@progbits,_ZNSt6vectorIN5arrow7compute9ExecValueESaIS2_EEC5Ev,comdat
	.align 2
	.weak	_ZNSt6vectorIN5arrow7compute9ExecValueESaIS2_EEC2Ev
	.type	_ZNSt6vectorIN5arrow7compute9ExecValueESaIS2_EEC2Ev, @function
_ZNSt6vectorIN5arrow7compute9ExecValueESaIS2_EEC2Ev:
.LFB7573:
	.loc 20 551 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3873:
	.loc 20 551 7
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12_Vector_baseIN5arrow7compute9ExecValueESaIS2_EEC2Ev@PLT
.LBE3873:
	.loc 20 551 7 is_stmt 0 discriminator 1
	nop
	.loc 20 551 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7573:
	.size	_ZNSt6vectorIN5arrow7compute9ExecValueESaIS2_EEC2Ev, .-_ZNSt6vectorIN5arrow7compute9ExecValueESaIS2_EEC2Ev
	.weak	_ZNSt6vectorIN5arrow7compute9ExecValueESaIS2_EEC1Ev
	.set	_ZNSt6vectorIN5arrow7compute9ExecValueESaIS2_EEC1Ev,_ZNSt6vectorIN5arrow7compute9ExecValueESaIS2_EEC2Ev
	.section	.text._ZN5arrow7compute8ExecSpanC2ERKNS0_9ExecBatchE,"axG",@progbits,_ZN5arrow7compute8ExecSpanC5ERKNS0_9ExecBatchE,comdat
	.align 2
	.weak	_ZN5arrow7compute8ExecSpanC2ERKNS0_9ExecBatchE
	.type	_ZN5arrow7compute8ExecSpanC2ERKNS0_9ExecBatchE, @function
_ZN5arrow7compute8ExecSpanC2ERKNS0_9ExecBatchE:
.LFB7575:
	.loc 31 379 12 is_stmt 1
	.cfi_startproc
	.cfi_personality 0x9b,DW.ref.__gxx_personality_v0
	.cfi_lsda 0x1b,.LLSDA7575
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	pushq	%rbx
	subq	$56, %rsp
	.cfi_offset 3, -24
	movq	%rdi, -56(%rbp)
	movq	%rsi, -64(%rbp)
.LBB3874:
	.loc 31 379 45
	movq	-56(%rbp), %rax
	movq	$0, (%rax)
	movq	-56(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rdi
	call	_ZNSt6vectorIN5arrow7compute9ExecValueESaIS2_EEC1Ev@PLT
.LBB3875:
	.loc 31 380 26
	movq	-64(%rbp), %rax
	movq	56(%rax), %rdx
	.loc 31 380 18
	movq	-56(%rbp), %rax
	movq	%rdx, (%rax)
	.loc 31 381 24
	movq	-56(%rbp), %rax
	leaq	8(%rax), %rbx
	movq	-64(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNKSt6vectorIN5arrow5DatumESaIS1_EE4sizeEv@PLT
	.loc 31 381 24 is_stmt 0 discriminator 1
	movq	%rax, %rsi
	movq	%rbx, %rdi
.LEHB10:
	call	_ZNSt6vectorIN5arrow7compute9ExecValueESaIS2_EE6resizeEm@PLT
.LBB3876:
	.loc 31 382 17 is_stmt 1
	movq	$0, -24(%rbp)
	.loc 31 382 5
	jmp	.L330
.L333:
.LBB3877:
	.loc 31 383 38
	movq	-24(%rbp), %rdx
	movq	-64(%rbp), %rax
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNK5arrow7compute9ExecBatchixImEERKNS_5DatumET_@PLT
	movq	%rax, -32(%rbp)
	.loc 31 384 45
	movq	-56(%rbp), %rax
	leaq	8(%rax), %rdx
	movq	-24(%rbp), %rax
	movq	%rax, %rsi
	movq	%rdx, %rdi
	call	_ZNSt6vectorIN5arrow7compute9ExecValueESaIS2_EEixEm@PLT
	movq	%rax, -40(%rbp)
	.loc 31 385 28
	movq	-32(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNK5arrow5Datum8is_arrayEv@PLT
	.loc 31 385 7 discriminator 1
	testb	%al, %al
	je	.L331
	.loc 31 386 28
	movq	-40(%rbp), %rbx
	.loc 31 386 44
	movq	-32(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNK5arrow5Datum5arrayEv@PLT
	.loc 31 386 45 discriminator 1
	movq	%rax, %rdi
	call	_ZNKSt19__shared_ptr_accessIN5arrow9ArrayDataELN9__gnu_cxx12_Lock_policyE2ELb0ELb0EEdeEv@PLT
	.loc 31 386 28 discriminator 2
	movq	%rax, %rsi
	movq	%rbx, %rdi
	call	_ZN5arrow7compute9ExecValue8SetArrayERKNS_9ArrayDataE@PLT
	jmp	.L332
.L331:
	.loc 31 388 29
	movq	-40(%rbp), %rbx
	.loc 31 388 45
	movq	-32(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNK5arrow5Datum6scalarEv@PLT
.LEHE10:
	.loc 31 388 51 discriminator 1
	movq	%rax, %rdi
	call	_ZNKSt12__shared_ptrIN5arrow6ScalarELN9__gnu_cxx12_Lock_policyE2EE3getEv@PLT
	.loc 31 388 29 discriminator 2
	movq	%rax, %rsi
	movq	%rbx, %rdi
	call	_ZN5arrow7compute9ExecValue9SetScalarEPKNS_6ScalarE@PLT
.L332:
.LBE3877:
	.loc 31 382 5 discriminator 1
	addq	$1, -24(%rbp)
.L330:
	.loc 31 382 45 discriminator 2
	movq	-64(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNKSt6vectorIN5arrow5DatumESaIS1_EE4sizeEv@PLT
	.loc 31 382 26 discriminator 3
	cmpq	%rax, -24(%rbp)
	setb	%al
	testb	%al, %al
	jne	.L333
.LBE3876:
.LBE3875:
.LBE3874:
	.loc 31 391 3
	jmp	.L336
.L335:
.LBB3878:
	.loc 31 391 3 is_stmt 0 discriminator 1
	movq	%rax, %rbx
	movq	-56(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rdi
	call	_ZNSt6vectorIN5arrow7compute9ExecValueESaIS2_EED1Ev@PLT
	movq	%rbx, %rax
	movq	%rax, %rdi
.LEHB11:
	call	_Unwind_Resume@PLT
.LEHE11:
.L336:
.LBE3878:
	.loc 31 391 3
	movq	-8(%rbp), %rbx
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7575:
	.section	.gcc_except_table._ZN5arrow7compute8ExecSpanC2ERKNS0_9ExecBatchE,"aG",@progbits,_ZN5arrow7compute8ExecSpanC5ERKNS0_9ExecBatchE,comdat
.LLSDA7575:
	.byte	0xff
	.byte	0xff
	.byte	0x1
	.uleb128 .LLSDACSE7575-.LLSDACSB7575
.LLSDACSB7575:
	.uleb128 .LEHB10-.LFB7575
	.uleb128 .LEHE10-.LEHB10
	.uleb128 .L335-.LFB7575
	.uleb128 0
	.uleb128 .LEHB11-.LFB7575
	.uleb128 .LEHE11-.LEHB11
	.uleb128 0
	.uleb128 0
.LLSDACSE7575:
	.section	.text._ZN5arrow7compute8ExecSpanC2ERKNS0_9ExecBatchE,"axG",@progbits,_ZN5arrow7compute8ExecSpanC5ERKNS0_9ExecBatchE,comdat
	.size	_ZN5arrow7compute8ExecSpanC2ERKNS0_9ExecBatchE, .-_ZN5arrow7compute8ExecSpanC2ERKNS0_9ExecBatchE
	.weak	_ZN5arrow7compute8ExecSpanC1ERKNS0_9ExecBatchE
	.set	_ZN5arrow7compute8ExecSpanC1ERKNS0_9ExecBatchE,_ZN5arrow7compute8ExecSpanC2ERKNS0_9ExecBatchE
	.section	.text._ZNK5arrow7compute8ExecSpan10num_valuesEv,"axG",@progbits,_ZNK5arrow7compute8ExecSpan10num_valuesEv,comdat
	.align 2
	.weak	_ZNK5arrow7compute8ExecSpan10num_valuesEv
	.type	_ZNK5arrow7compute8ExecSpan10num_valuesEv, @function
_ZNK5arrow7compute8ExecSpan10num_valuesEv:
.LFB7578:
	.loc 31 400 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	.loc 31 400 63
	movq	-8(%rbp), %rax
	addq	$8, %rax
	movq	%rax, %rdi
	call	_ZNKSt6vectorIN5arrow7compute9ExecValueESaIS2_EE4sizeEv@PLT
	.loc 31 400 68
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7578:
	.size	_ZNK5arrow7compute8ExecSpan10num_valuesEv, .-_ZNK5arrow7compute8ExecSpan10num_valuesEv
	.section	.text._ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC2Ev,"axG",@progbits,_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC5Ev,comdat
	.align 2
	.weak	_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC2Ev
	.type	_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC2Ev, @function
_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC2Ev:
.LFB7589:
	.loc 20 321 7
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3879:
	.loc 20 321 7
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EE12_Vector_implC1EvQ26is_default_constructible_vIN9__gnu_cxx14__alloc_traitsIT0_NS7_10value_typeEE6rebindIT_E5otherEE@PLT
.LBE3879:
	.loc 20 321 7 is_stmt 0 discriminator 1
	nop
	.loc 20 321 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7589:
	.size	_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC2Ev, .-_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC2Ev
	.weak	_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC1Ev
	.set	_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC1Ev,_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC2Ev
	.section	.text._ZNSt6vectorIN5arrow5DatumESaIS1_EEC2Ev,"axG",@progbits,_ZNSt6vectorIN5arrow5DatumESaIS1_EEC5Ev,comdat
	.align 2
	.weak	_ZNSt6vectorIN5arrow5DatumESaIS1_EEC2Ev
	.type	_ZNSt6vectorIN5arrow5DatumESaIS1_EEC2Ev, @function
_ZNSt6vectorIN5arrow5DatumESaIS1_EEC2Ev:
.LFB7591:
	.loc 20 551 7 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3880:
	.loc 20 551 7
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt12_Vector_baseIN5arrow5DatumESaIS1_EEC2Ev@PLT
.LBE3880:
	.loc 20 551 7 is_stmt 0 discriminator 1
	nop
	.loc 20 551 7
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7591:
	.size	_ZNSt6vectorIN5arrow5DatumESaIS1_EEC2Ev, .-_ZNSt6vectorIN5arrow5DatumESaIS1_EEC2Ev
	.weak	_ZNSt6vectorIN5arrow5DatumESaIS1_EEC1Ev
	.set	_ZNSt6vectorIN5arrow5DatumESaIS1_EEC1Ev,_ZNSt6vectorIN5arrow5DatumESaIS1_EEC2Ev
	.section	.text._ZN5arrow7compute9ExecBatchD2Ev,"axG",@progbits,_ZN5arrow7compute9ExecBatchD5Ev,comdat
	.align 2
	.weak	_ZN5arrow7compute9ExecBatchD2Ev
	.type	_ZN5arrow7compute9ExecBatchD2Ev, @function
_ZN5arrow7compute9ExecBatchD2Ev:
.LFB7596:
	.loc 31 174 21 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3881:
	.loc 31 174 21
	movq	-8(%rbp), %rax
	addq	$40, %rax
	movq	%rax, %rdi
	call	_ZN5arrow7compute10ExpressionD1Ev@PLT
	.loc 31 174 21 is_stmt 0 discriminator 1
	movq	-8(%rbp), %rax
	addq	$24, %rax
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow7compute15SelectionVectorEED1Ev@PLT
	.loc 31 174 21 discriminator 2
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt6vectorIN5arrow5DatumESaIS1_EED1Ev@PLT
.LBE3881:
	.loc 31 174 21 discriminator 3
	nop
	.loc 31 174 21
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7596:
	.size	_ZN5arrow7compute9ExecBatchD2Ev, .-_ZN5arrow7compute9ExecBatchD2Ev
	.weak	_ZN5arrow7compute9ExecBatchD1Ev
	.set	_ZN5arrow7compute9ExecBatchD1Ev,_ZN5arrow7compute9ExecBatchD2Ev
	.section	.text._ZN5arrow5DatumD2Ev,"axG",@progbits,_ZN5arrow5DatumD5Ev,comdat
	.align 2
	.weak	_ZN5arrow5DatumD2Ev
	.type	_ZN5arrow5DatumD2Ev, @function
_ZN5arrow5DatumD2Ev:
.LFB7599:
	.loc 29 46 21 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
.LBB3882:
	.loc 29 46 21
	movq	-8(%rbp), %rax
	movq	%rax, %rdi
	call	_ZNSt7variantIJN5arrow5Datum5EmptyESt10shared_ptrINS0_6ScalarEES3_INS0_9ArrayDataEES3_INS0_12ChunkedArrayEES3_INS0_11RecordBatchEES3_INS0_5TableEEEED1Ev@PLT
.LBE3882:
	.loc 29 46 21 is_stmt 0 discriminator 1
	nop
	.loc 29 46 21
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7599:
	.size	_ZN5arrow5DatumD2Ev, .-_ZN5arrow5DatumD2Ev
	.weak	_ZN5arrow5DatumD1Ev
	.set	_ZN5arrow5DatumD1Ev,_ZN5arrow5DatumD2Ev
	.section	.text._ZN5arrow7compute10ExpressionC2EOS1_,"axG",@progbits,_ZN5arrow7compute10ExpressionC5EOS1_,comdat
	.align 2
	.weak	_ZN5arrow7compute10ExpressionC2EOS1_
	.type	_ZN5arrow7compute10ExpressionC2EOS1_, @function
_ZN5arrow7compute10ExpressionC2EOS1_:
.LFB7603:
	.loc 30 45 20 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
.LBB3883:
	.loc 30 45 20
	movq	-8(%rbp), %rax
	movq	-16(%rbp), %rdx
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrISt7variantIJN5arrow5DatumENS1_7compute10Expression9ParameterENS4_4CallEEEEC1EOS8_@PLT
.LBE3883:
	.loc 30 45 20 is_stmt 0 discriminator 1
	nop
	.loc 30 45 20
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7603:
	.size	_ZN5arrow7compute10ExpressionC2EOS1_, .-_ZN5arrow7compute10ExpressionC2EOS1_
	.weak	_ZN5arrow7compute10ExpressionC1EOS1_
	.set	_ZN5arrow7compute10ExpressionC1EOS1_,_ZN5arrow7compute10ExpressionC2EOS1_
	.section	.text._ZN5arrow7compute9ExecBatchC2EOS1_,"axG",@progbits,_ZN5arrow7compute9ExecBatchC5EOS1_,comdat
	.align 2
	.weak	_ZN5arrow7compute9ExecBatchC2EOS1_
	.type	_ZN5arrow7compute9ExecBatchC2EOS1_, @function
_ZN5arrow7compute9ExecBatchC2EOS1_:
.LFB7605:
	.loc 31 174 21 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	subq	$16, %rsp
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
.LBB3884:
	.loc 31 174 21
	movq	-8(%rbp), %rax
	movq	-16(%rbp), %rdx
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt6vectorIN5arrow5DatumESaIS1_EEC1EOS3_@PLT
	.loc 31 174 21 is_stmt 0 discriminator 1
	movq	-8(%rbp), %rax
	addq	$24, %rax
	movq	-16(%rbp), %rdx
	addq	$24, %rdx
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZNSt10shared_ptrIN5arrow7compute15SelectionVectorEEC1EOS3_@PLT
	.loc 31 174 21 discriminator 2
	movq	-8(%rbp), %rax
	addq	$40, %rax
	movq	-16(%rbp), %rdx
	addq	$40, %rdx
	movq	%rdx, %rsi
	movq	%rax, %rdi
	call	_ZN5arrow7compute10ExpressionC1EOS1_@PLT
	.loc 31 174 21 discriminator 3
	movq	-16(%rbp), %rax
	movq	56(%rax), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, 56(%rax)
	movq	-16(%rbp), %rax
	movq	64(%rax), %rdx
	movq	-8(%rbp), %rax
	movq	%rdx, 64(%rax)
.LBE3884:
	nop
	.loc 31 174 21
	leave
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7605:
	.size	_ZN5arrow7compute9ExecBatchC2EOS1_, .-_ZN5arrow7compute9ExecBatchC2EOS1_
	.weak	_ZN5arrow7compute9ExecBatchC1EOS1_
	.set	_ZN5arrow7compute9ExecBatchC1EOS1_,_ZN5arrow7compute9ExecBatchC2EOS1_
	.section	.text._ZNSt12_Vector_baseIlSaIlEE12_Vector_implD2Ev,"axG",@progbits,_ZNSt12_Vector_baseIlSaIlEE12_Vector_implD5Ev,comdat
	.align 2
	.weak	_ZNSt12_Vector_baseIlSaIlEE12_Vector_implD2Ev
	.type	_ZNSt12_Vector_baseIlSaIlEE12_Vector_implD2Ev, @function
_ZNSt12_Vector_baseIlSaIlEE12_Vector_implD2Ev:
.LFB7778:
	.loc 20 139 14 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -24(%rbp)
	movq	-24(%rbp), %rax
	movq	%rax, -8(%rbp)
.LBB3885:
.LBB3886:
.LBB3887:
	.loc 9 189 39
	nop
.LBE3887:
.LBE3886:
.LBE3885:
	.loc 20 139 14 discriminator 1
	nop
	.loc 20 139 14 is_stmt 0
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE7778:
	.size	_ZNSt12_Vector_baseIlSaIlEE12_Vector_implD2Ev, .-_ZNSt12_Vector_baseIlSaIlEE12_Vector_implD2Ev
	.weak	_ZNSt12_Vector_baseIlSaIlEE12_Vector_implD1Ev
	.set	_ZNSt12_Vector_baseIlSaIlEE12_Vector_implD1Ev,_ZNSt12_Vector_baseIlSaIlEE12_Vector_implD2Ev
	.section	.text._ZN5arrow18TypedChunkLocationIiEC2Eii,"axG",@progbits,_ZN5arrow18TypedChunkLocationIiEC5Eii,comdat
	.align 2
	.weak	_ZN5arrow18TypedChunkLocationIiEC2Eii
	.type	_ZN5arrow18TypedChunkLocationIiEC2Eii, @function
_ZN5arrow18TypedChunkLocationIiEC2Eii:
.LFB11916:
	.file 32 "/home/ndrandal/encultured-workspace/trees/chart-fill-history-regions-computed-by-k/ENC-1897-krn-data/build/_deps/arrow-src/cpp/src/arrow/chunk_resolver.h"
	.loc 32 50 3 is_stmt 1
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	movl	%esi, -12(%rbp)
	movl	%edx, -16(%rbp)
.LBB3888:
	.loc 32 51 9
	movq	-8(%rbp), %rax
	movl	-12(%rbp), %edx
	movl	%edx, (%rax)
	.loc 32 51 35
	movq	-8(%rbp), %rax
	movl	-16(%rbp), %edx
	movl	%edx, 4(%rax)
.LBE3888:
	.loc 32 54 3
	nop
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE11916:
	.size	_ZN5arrow18TypedChunkLocationIiEC2Eii, .-_ZN5arrow18TypedChunkLocationIiEC2Eii
	.weak	_ZN5arrow18TypedChunkLocationIiEC1Eii
	.set	_ZN5arrow18TypedChunkLocationIiEC1Eii,_ZN5arrow18TypedChunkLocationIiEC2Eii
	.section	.text._ZNK5arrow18TypedChunkLocationIiEeqES1_,"axG",@progbits,_ZNK5arrow18TypedChunkLocationIiEeqES1_,comdat
	.align 2
	.weak	_ZNK5arrow18TypedChunkLocationIiEeqES1_
	.type	_ZNK5arrow18TypedChunkLocationIiEeqES1_, @function
_ZNK5arrow18TypedChunkLocationIiEeqES1_:
.LFB11918:
	.loc 32 56 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	.loc 32 57 12
	movq	-8(%rbp), %rax
	movl	(%rax), %edx
	.loc 32 57 33
	movl	-16(%rbp), %eax
	.loc 32 57 45
	cmpl	%eax, %edx
	jne	.L348
	.loc 32 57 48 discriminator 1
	movq	-8(%rbp), %rax
	movl	4(%rax), %edx
	.loc 32 57 72 discriminator 1
	movl	-12(%rbp), %eax
	.loc 32 57 45 discriminator 1
	cmpl	%eax, %edx
	jne	.L348
	.loc 32 57 45 is_stmt 0 discriminator 2
	movl	$1, %eax
	jmp	.L349
.L348:
	.loc 32 57 45 discriminator 3
	movl	$0, %eax
.L349:
	.loc 32 58 3 is_stmt 1
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE11918:
	.size	_ZNK5arrow18TypedChunkLocationIiEeqES1_, .-_ZNK5arrow18TypedChunkLocationIiEeqES1_
	.section	.text._ZN5arrow18TypedChunkLocationIsEC2Ess,"axG",@progbits,_ZN5arrow18TypedChunkLocationIsEC5Ess,comdat
	.align 2
	.weak	_ZN5arrow18TypedChunkLocationIsEC2Ess
	.type	_ZN5arrow18TypedChunkLocationIsEC2Ess, @function
_ZN5arrow18TypedChunkLocationIsEC2Ess:
.LFB11920:
	.loc 32 50 3
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	movw	%si, -10(%rbp)
	movw	%dx, -12(%rbp)
.LBB3889:
	.loc 32 51 9
	movq	-8(%rbp), %rax
	movzwl	-10(%rbp), %edx
	movw	%dx, (%rax)
	.loc 32 51 35
	movq	-8(%rbp), %rax
	movzwl	-12(%rbp), %edx
	movw	%dx, 2(%rax)
.LBE3889:
	.loc 32 54 3
	nop
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE11920:
	.size	_ZN5arrow18TypedChunkLocationIsEC2Ess, .-_ZN5arrow18TypedChunkLocationIsEC2Ess
	.weak	_ZN5arrow18TypedChunkLocationIsEC1Ess
	.set	_ZN5arrow18TypedChunkLocationIsEC1Ess,_ZN5arrow18TypedChunkLocationIsEC2Ess
	.section	.text._ZNK5arrow18TypedChunkLocationIsEeqES1_,"axG",@progbits,_ZNK5arrow18TypedChunkLocationIsEeqES1_,comdat
	.align 2
	.weak	_ZNK5arrow18TypedChunkLocationIsEeqES1_
	.type	_ZNK5arrow18TypedChunkLocationIsEeqES1_, @function
_ZNK5arrow18TypedChunkLocationIsEeqES1_:
.LFB11922:
	.loc 32 56 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	movl	%esi, -12(%rbp)
	.loc 32 57 12
	movq	-8(%rbp), %rax
	movzwl	(%rax), %edx
	.loc 32 57 33
	movzwl	-12(%rbp), %eax
	.loc 32 57 45
	cmpw	%ax, %dx
	jne	.L353
	.loc 32 57 48 discriminator 1
	movq	-8(%rbp), %rax
	movzwl	2(%rax), %edx
	.loc 32 57 72 discriminator 1
	movzwl	-10(%rbp), %eax
	.loc 32 57 45 discriminator 1
	cmpw	%ax, %dx
	jne	.L353
	.loc 32 57 45 is_stmt 0 discriminator 2
	movl	$1, %eax
	jmp	.L354
.L353:
	.loc 32 57 45 discriminator 3
	movl	$0, %eax
.L354:
	.loc 32 58 3 is_stmt 1
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE11922:
	.size	_ZNK5arrow18TypedChunkLocationIsEeqES1_, .-_ZNK5arrow18TypedChunkLocationIsEeqES1_
	.section	.text._ZN5arrow18TypedChunkLocationIaEC2Eaa,"axG",@progbits,_ZN5arrow18TypedChunkLocationIaEC5Eaa,comdat
	.align 2
	.weak	_ZN5arrow18TypedChunkLocationIaEC2Eaa
	.type	_ZN5arrow18TypedChunkLocationIaEC2Eaa, @function
_ZN5arrow18TypedChunkLocationIaEC2Eaa:
.LFB11924:
	.loc 32 50 3
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	movb	%sil, -9(%rbp)
	movb	%dl, -10(%rbp)
.LBB3890:
	.loc 32 51 9
	movq	-8(%rbp), %rax
	movzbl	-9(%rbp), %edx
	movb	%dl, (%rax)
	.loc 32 51 35
	movq	-8(%rbp), %rax
	movzbl	-10(%rbp), %edx
	movb	%dl, 1(%rax)
.LBE3890:
	.loc 32 54 3
	nop
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE11924:
	.size	_ZN5arrow18TypedChunkLocationIaEC2Eaa, .-_ZN5arrow18TypedChunkLocationIaEC2Eaa
	.weak	_ZN5arrow18TypedChunkLocationIaEC1Eaa
	.set	_ZN5arrow18TypedChunkLocationIaEC1Eaa,_ZN5arrow18TypedChunkLocationIaEC2Eaa
	.section	.text._ZNK5arrow18TypedChunkLocationIaEeqES1_,"axG",@progbits,_ZNK5arrow18TypedChunkLocationIaEeqES1_,comdat
	.align 2
	.weak	_ZNK5arrow18TypedChunkLocationIaEeqES1_
	.type	_ZNK5arrow18TypedChunkLocationIaEeqES1_, @function
_ZNK5arrow18TypedChunkLocationIaEeqES1_:
.LFB11926:
	.loc 32 56 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	movw	%si, -10(%rbp)
	.loc 32 57 12
	movq	-8(%rbp), %rax
	movzbl	(%rax), %edx
	.loc 32 57 33
	movzbl	-10(%rbp), %eax
	.loc 32 57 45
	cmpb	%al, %dl
	jne	.L358
	.loc 32 57 48 discriminator 1
	movq	-8(%rbp), %rax
	movzbl	1(%rax), %edx
	.loc 32 57 72 discriminator 1
	movzbl	-9(%rbp), %eax
	.loc 32 57 45 discriminator 1
	cmpb	%al, %dl
	jne	.L358
	.loc 32 57 45 is_stmt 0 discriminator 2
	movl	$1, %eax
	jmp	.L359
.L358:
	.loc 32 57 45 discriminator 3
	movl	$0, %eax
.L359:
	.loc 32 58 3 is_stmt 1
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE11926:
	.size	_ZNK5arrow18TypedChunkLocationIaEeqES1_, .-_ZNK5arrow18TypedChunkLocationIaEeqES1_
	.section	.text._ZN5arrow18TypedChunkLocationIhEC2Ehh,"axG",@progbits,_ZN5arrow18TypedChunkLocationIhEC5Ehh,comdat
	.align 2
	.weak	_ZN5arrow18TypedChunkLocationIhEC2Ehh
	.type	_ZN5arrow18TypedChunkLocationIhEC2Ehh, @function
_ZN5arrow18TypedChunkLocationIhEC2Ehh:
.LFB11928:
	.loc 32 50 3
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	movb	%sil, -9(%rbp)
	movb	%dl, -10(%rbp)
.LBB3891:
	.loc 32 51 9
	movq	-8(%rbp), %rax
	movzbl	-9(%rbp), %edx
	movb	%dl, (%rax)
	.loc 32 51 35
	movq	-8(%rbp), %rax
	movzbl	-10(%rbp), %edx
	movb	%dl, 1(%rax)
.LBE3891:
	.loc 32 54 3
	nop
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE11928:
	.size	_ZN5arrow18TypedChunkLocationIhEC2Ehh, .-_ZN5arrow18TypedChunkLocationIhEC2Ehh
	.weak	_ZN5arrow18TypedChunkLocationIhEC1Ehh
	.set	_ZN5arrow18TypedChunkLocationIhEC1Ehh,_ZN5arrow18TypedChunkLocationIhEC2Ehh
	.section	.text._ZNK5arrow18TypedChunkLocationIhEeqES1_,"axG",@progbits,_ZNK5arrow18TypedChunkLocationIhEeqES1_,comdat
	.align 2
	.weak	_ZNK5arrow18TypedChunkLocationIhEeqES1_
	.type	_ZNK5arrow18TypedChunkLocationIhEeqES1_, @function
_ZNK5arrow18TypedChunkLocationIhEeqES1_:
.LFB11930:
	.loc 32 56 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	movw	%si, -10(%rbp)
	.loc 32 57 12
	movq	-8(%rbp), %rax
	movzbl	(%rax), %edx
	.loc 32 57 33
	movzbl	-10(%rbp), %eax
	.loc 32 57 45
	cmpb	%al, %dl
	jne	.L363
	.loc 32 57 48 discriminator 1
	movq	-8(%rbp), %rax
	movzbl	1(%rax), %edx
	.loc 32 57 72 discriminator 1
	movzbl	-9(%rbp), %eax
	.loc 32 57 45 discriminator 1
	cmpb	%al, %dl
	jne	.L363
	.loc 32 57 45 is_stmt 0 discriminator 2
	movl	$1, %eax
	jmp	.L364
.L363:
	.loc 32 57 45 discriminator 3
	movl	$0, %eax
.L364:
	.loc 32 58 3 is_stmt 1
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE11930:
	.size	_ZNK5arrow18TypedChunkLocationIhEeqES1_, .-_ZNK5arrow18TypedChunkLocationIhEeqES1_
	.section	.text._ZN5arrow18TypedChunkLocationItEC2Ett,"axG",@progbits,_ZN5arrow18TypedChunkLocationItEC5Ett,comdat
	.align 2
	.weak	_ZN5arrow18TypedChunkLocationItEC2Ett
	.type	_ZN5arrow18TypedChunkLocationItEC2Ett, @function
_ZN5arrow18TypedChunkLocationItEC2Ett:
.LFB11932:
	.loc 32 50 3
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	movw	%si, -10(%rbp)
	movw	%dx, -12(%rbp)
.LBB3892:
	.loc 32 51 9
	movq	-8(%rbp), %rax
	movzwl	-10(%rbp), %edx
	movw	%dx, (%rax)
	.loc 32 51 35
	movq	-8(%rbp), %rax
	movzwl	-12(%rbp), %edx
	movw	%dx, 2(%rax)
.LBE3892:
	.loc 32 54 3
	nop
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE11932:
	.size	_ZN5arrow18TypedChunkLocationItEC2Ett, .-_ZN5arrow18TypedChunkLocationItEC2Ett
	.weak	_ZN5arrow18TypedChunkLocationItEC1Ett
	.set	_ZN5arrow18TypedChunkLocationItEC1Ett,_ZN5arrow18TypedChunkLocationItEC2Ett
	.section	.text._ZNK5arrow18TypedChunkLocationItEeqES1_,"axG",@progbits,_ZNK5arrow18TypedChunkLocationItEeqES1_,comdat
	.align 2
	.weak	_ZNK5arrow18TypedChunkLocationItEeqES1_
	.type	_ZNK5arrow18TypedChunkLocationItEeqES1_, @function
_ZNK5arrow18TypedChunkLocationItEeqES1_:
.LFB11934:
	.loc 32 56 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	movl	%esi, -12(%rbp)
	.loc 32 57 12
	movq	-8(%rbp), %rax
	movzwl	(%rax), %edx
	.loc 32 57 33
	movzwl	-12(%rbp), %eax
	.loc 32 57 45
	cmpw	%ax, %dx
	jne	.L368
	.loc 32 57 48 discriminator 1
	movq	-8(%rbp), %rax
	movzwl	2(%rax), %edx
	.loc 32 57 72 discriminator 1
	movzwl	-10(%rbp), %eax
	.loc 32 57 45 discriminator 1
	cmpw	%ax, %dx
	jne	.L368
	.loc 32 57 45 is_stmt 0 discriminator 2
	movl	$1, %eax
	jmp	.L369
.L368:
	.loc 32 57 45 discriminator 3
	movl	$0, %eax
.L369:
	.loc 32 58 3 is_stmt 1
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE11934:
	.size	_ZNK5arrow18TypedChunkLocationItEeqES1_, .-_ZNK5arrow18TypedChunkLocationItEeqES1_
	.section	.text._ZN5arrow18TypedChunkLocationIjEC2Ejj,"axG",@progbits,_ZN5arrow18TypedChunkLocationIjEC5Ejj,comdat
	.align 2
	.weak	_ZN5arrow18TypedChunkLocationIjEC2Ejj
	.type	_ZN5arrow18TypedChunkLocationIjEC2Ejj, @function
_ZN5arrow18TypedChunkLocationIjEC2Ejj:
.LFB11936:
	.loc 32 50 3
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	movl	%esi, -12(%rbp)
	movl	%edx, -16(%rbp)
.LBB3893:
	.loc 32 51 9
	movq	-8(%rbp), %rax
	movl	-12(%rbp), %edx
	movl	%edx, (%rax)
	.loc 32 51 35
	movq	-8(%rbp), %rax
	movl	-16(%rbp), %edx
	movl	%edx, 4(%rax)
.LBE3893:
	.loc 32 54 3
	nop
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE11936:
	.size	_ZN5arrow18TypedChunkLocationIjEC2Ejj, .-_ZN5arrow18TypedChunkLocationIjEC2Ejj
	.weak	_ZN5arrow18TypedChunkLocationIjEC1Ejj
	.set	_ZN5arrow18TypedChunkLocationIjEC1Ejj,_ZN5arrow18TypedChunkLocationIjEC2Ejj
	.section	.text._ZNK5arrow18TypedChunkLocationIjEeqES1_,"axG",@progbits,_ZNK5arrow18TypedChunkLocationIjEeqES1_,comdat
	.align 2
	.weak	_ZNK5arrow18TypedChunkLocationIjEeqES1_
	.type	_ZNK5arrow18TypedChunkLocationIjEeqES1_, @function
_ZNK5arrow18TypedChunkLocationIjEeqES1_:
.LFB11938:
	.loc 32 56 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	.loc 32 57 12
	movq	-8(%rbp), %rax
	movl	(%rax), %edx
	.loc 32 57 33
	movl	-16(%rbp), %eax
	.loc 32 57 45
	cmpl	%eax, %edx
	jne	.L373
	.loc 32 57 48 discriminator 1
	movq	-8(%rbp), %rax
	movl	4(%rax), %edx
	.loc 32 57 72 discriminator 1
	movl	-12(%rbp), %eax
	.loc 32 57 45 discriminator 1
	cmpl	%eax, %edx
	jne	.L373
	.loc 32 57 45 is_stmt 0 discriminator 2
	movl	$1, %eax
	jmp	.L374
.L373:
	.loc 32 57 45 discriminator 3
	movl	$0, %eax
.L374:
	.loc 32 58 3 is_stmt 1
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE11938:
	.size	_ZNK5arrow18TypedChunkLocationIjEeqES1_, .-_ZNK5arrow18TypedChunkLocationIjEeqES1_
	.section	.text._ZN5arrow18TypedChunkLocationIlEC2Ell,"axG",@progbits,_ZN5arrow18TypedChunkLocationIlEC5Ell,comdat
	.align 2
	.weak	_ZN5arrow18TypedChunkLocationIlEC2Ell
	.type	_ZN5arrow18TypedChunkLocationIlEC2Ell, @function
_ZN5arrow18TypedChunkLocationIlEC2Ell:
.LFB11912:
	.loc 32 50 3
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	movq	%rsi, -16(%rbp)
	movq	%rdx, -24(%rbp)
.LBB3894:
	.loc 32 51 9
	movq	-8(%rbp), %rax
	movq	-16(%rbp), %rdx
	movq	%rdx, (%rax)
	.loc 32 51 35
	movq	-8(%rbp), %rax
	movq	-24(%rbp), %rdx
	movq	%rdx, 8(%rax)
.LBE3894:
	.loc 32 54 3
	nop
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE11912:
	.size	_ZN5arrow18TypedChunkLocationIlEC2Ell, .-_ZN5arrow18TypedChunkLocationIlEC2Ell
	.weak	_ZN5arrow18TypedChunkLocationIlEC1Ell
	.set	_ZN5arrow18TypedChunkLocationIlEC1Ell,_ZN5arrow18TypedChunkLocationIlEC2Ell
	.section	.text._ZNK5arrow18TypedChunkLocationIlEeqES1_,"axG",@progbits,_ZNK5arrow18TypedChunkLocationIlEeqES1_,comdat
	.align 2
	.weak	_ZNK5arrow18TypedChunkLocationIlEeqES1_
	.type	_ZNK5arrow18TypedChunkLocationIlEeqES1_, @function
_ZNK5arrow18TypedChunkLocationIlEeqES1_:
.LFB11939:
	.loc 32 56 8
	.cfi_startproc
	pushq	%rbp
	.cfi_def_cfa_offset 16
	.cfi_offset 6, -16
	movq	%rsp, %rbp
	.cfi_def_cfa_register 6
	movq	%rdi, -8(%rbp)
	movq	%rsi, %rax
	movq	%rdx, %rcx
	movq	%rax, %rax
	movl	$0, %edx
	movq	%rcx, %rdx
	movq	%rax, -32(%rbp)
	movq	%rdx, -24(%rbp)
	.loc 32 57 12
	movq	-8(%rbp), %rax
	movq	(%rax), %rdx
	.loc 32 57 33
	movq	-32(%rbp), %rax
	.loc 32 57 45
	cmpq	%rax, %rdx
	jne	.L378
	.loc 32 57 48 discriminator 1
	movq	-8(%rbp), %rax
	movq	8(%rax), %rdx
	.loc 32 57 72 discriminator 1
	movq	-24(%rbp), %rax
	.loc 32 57 45 discriminator 1
	cmpq	%rax, %rdx
	jne	.L378
	.loc 32 57 45 is_stmt 0 discriminator 2
	movl	$1, %eax
	jmp	.L379
.L378:
	.loc 32 57 45 discriminator 3
	movl	$0, %eax
.L379:
	.loc 32 58 3 is_stmt 1
	popq	%rbp
	.cfi_def_cfa 7, 8
	ret
	.cfi_endproc
.LFE11939:
	.size	_ZNK5arrow18TypedChunkLocationIlEeqES1_, .-_ZNK5arrow18TypedChunkLocationIlEeqES1_
	.section	.text._ZN5arrow18TypedChunkLocationImEC2Emm,"axG",@progbits,_ZN5arrow18TypedChunkLocationImEC5Emm,comdat
	.align 2
	.weak	_ZN5arrow18TypedChunkLocationImEC2Emm
	.type	_ZN5arrow18TypedChunkLocationImEC2Emm, @function
_ZN5arrow18TypedChunkLocationImEC2Emm:
.LFB11941:
	.loc 32 50 3
	.cfi_startproc
	pushq	%rbp
	.cfi_