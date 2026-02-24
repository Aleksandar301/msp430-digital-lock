;-------------------------------------------------------------------------------
; MSP430 Assembler Code Template for use with TI Code Composer Studio
;
;
;-------------------------------------------------------------------------------
            .cdecls C,LIST,"msp430.h"       ; Include device header file

;-------------------------------------------------------------------------------
			.ref	WriteLed				; reference the extern function
			.ref	disp1					; reference the global variable
			.ref	disp2					; reference the global variable

;-------------------------------------------------------------------------------
			.text
CCR0ISR		push.w R12
			bit.b #BIT0, &P7OUT
			jnz second
			bis.b #BIT0, &P7OUT
			mov.b &disp2, R12
			call #WriteLed
			bic.b #BIT4, &P6OUT

			jmp end
second:		bis.b #BIT4, &P6OUT
			mov.b &disp1, R12
			call #WriteLed
			bic.b #BIT0, &P7OUT

end:		pop.w R12
			reti

;-------------------------------------------------------------------------------
; Interrupt Vectors
;-------------------------------------------------------------------------------
            .sect   ".int49"
            .short  CCR0ISR

