;
; SpeedTest 4-MPE quadrants: fill kernel for an MPE that can't run C (MPE 1, MPE 2,
; or MPE 0 in "ASM" mode).
;
; quad.c starts it with StartMPE(), which copies the parameter block below to
; $20100000 and this code to $20300000.  The code only uses relative branches and
; absolute local addresses, so it runs wherever it is copied (as in the SDK sample
; Multi-Processor/startmpe).
;
; Forever: fill the box (X0,Y0)-(X1,Y1) with direct-mode pixel DMAs of BW x BH,
; one shade per pass (8 shades of the colour in CHROMA), then count the pass in
; PASSES, which MPE 3 reads with CopyFromMPE().  Like the BIOS _DMABiLinear, each
; DMA is started only when the previous one has finished, so the C and assembly
; workers do the same work.
;

CMD     = $20100000     ; DMA command: flags, base, xinfo, yinfo, colour (5 longs)
CMD_X   = $20100008
CMD_Y   = $2010000c
CMD_C   = $20100010
X0      = $20100014
Y0      = $20100018
X1      = $2010001c     ; X0 + box width
Y1      = $20100020     ; Y0 + box height
BW      = $20100024     ; DMA block width
BH      = $20100028     ; DMA block height
CHROMA  = $2010002c     ; Cr Cb of the colour (Y is set per pass)
PASSES  = $20100030

	.export	_quad_kernel, _quad_kernel_size

	.text
	.align.v
_quad_kernel:
	mv_s	#0,r10			; r10 = passes done

pass:
	; colour = ((48 + (pass & 7) * 24) << 24) | CHROMA
	mv_s	r10,r0
	and	#7,r0
	lsl	#3,r0,r1		; r1 = shade * 8
	lsl	#4,r0,r2		; r2 = shade * 16
	add	r1,r2			; r2 = shade * 24
	add	#48,r2
	lsl	#24,r2
	ld_s	CHROMA,r3
	nop
	or	r3,r2			; r2 = this pass's colour

	ld_s	BW,r6
	ld_s	BH,r7
	ld_s	X1,r8
	ld_s	Y1,r9
	ld_s	Y0,r5			; r5 = y
	lsl	#16,r6,r11		; r11 = BW << 16 (xinfo length)
	lsl	#16,r7,r12		; r12 = BH << 16 (yinfo length)

yloop:
	ld_s	X0,r4			; r4 = x
	nop

xloop:
	; wait until the last DMA has finished before touching the command
wait:
	ld_s	mdmactl,r0
	nop
	and	#$1f,r0			; pending bit and active count
	bra	ne,wait,nop

	mv_s	r4,r13
	or	r11,r13
	st_s	r13,CMD_X		; xinfo = (BW << 16) | x
	mv_s	r5,r13
	or	r12,r13
	st_s	r13,CMD_Y		; yinfo = (BH << 16) | y
	st_s	r2,CMD_C
	mv_s	#CMD,r0
	st_s	r0,mdmacptr		; start the DMA

	add	r6,r4
	cmp	r8,r4
	bra	lt,xloop,nop

	add	r7,r5
	cmp	r9,r5
	bra	lt,yloop,nop

	add	#1,r10
	st_s	r10,PASSES
	bra	pass,nop

_quad_kernel_end:

	_quad_kernel_size = _quad_kernel_end - _quad_kernel
