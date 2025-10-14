#; _mreturn
	.file	"gret.s"
	.version	"01.01"
.text
	.align 4
.globl _mreturn
	.type	 _mreturn,@function
.globl mreturn
	.type	 mreturn,@function
_mreturn:	
#	;; Build our call frame
	pushl %eax		#; will be overwritten with original return addr
	jmp mreturn
