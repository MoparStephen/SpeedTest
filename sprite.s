;
; Image data for VMBalls (converted from the .raw files by rgb2ycrcb; see Makefile)
;
	.data
	.align.v
	.export	_sprites, _bg_picture, _bg_card

_sprites:
	.binclude "sprites.ycrcb"	; 8 sprites, 16x16 each

; The card comes first (since 2026-12-09): the N501 copied the card, then above
; $80080000, far more slowly than the picture below it. Swapped, each image's speed
; shows whether the address or the image matters.
	.align.v
_bg_card:
	.binclude "testcard.ycrcb"	; 360x240 colour test card

	.align.v
_bg_picture:
	.binclude "bg_picture.ycrcb"	; 360x240, picture with a black surround
