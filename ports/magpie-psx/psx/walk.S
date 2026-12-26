# The search's inner part by hand: what from_level() and on() of engine/search.h do, in the same order. The Mac runs the C; tools/bench.sh compares what they find.
# All that is read at every step lies in the fast memory: Gen at 0 (thresh 0, lim 4, conn 8, from 12, cur 16, z 20, want 24, wm 28, opens 30, laid 31, fix 32, slot 96), then what is put away for a letter while the
# words that go on with it are walked, 36 bytes each, then the letters' points and the highest bit of a set (search.h, FAST_PT and FAST_HIB).
# A set of letters has letter l at bit 31 - l, so that a shift by the arc itself, whose lowest five bits are the letter, brings the answer into the sign: a list is read at 4 instructions an arc
	.set noreorder
	.set noat
	.text
	.globl walk
#define q	$16
#define a	$17
#define t	$18
#define wm	$19
#define ms	$20
#define cs	$21
#define s	$22
#define w	$23
#define fr	$30
#define G	$28
#define u	$8
#define ms2	$9
#define cs2	$10
#define wm2	$11
#define m2	$12
#define T5	$13
#define T6	$14
#define T7	$15
#define th	$24
#define lim	$25
#define base	$7
#define mask	$3
#define st	$31
#define V	$2
#define A	$4
#define B_	$5
#define C	$6
#define FR0	136
#define PT	392
#define HIB	584
walk:	addiu	$sp, $sp, -64
	sw	$16, 24($sp)
	sw	$17, 28($sp)
	sw	$18, 32($sp)
	sw	$19, 36($sp)
	sw	$20, 40($sp)
	sw	$21, 44($sp)
	sw	$22, 48($sp)
	sw	$23, 52($sp)
	sw	$30, 56($sp)
	sw	$31, 60($sp)
	sw	$28, 20($sp)
	lui	G, 0x1F80
	sw	$5, 132(G)			# the square to go on from
	lui	$2, %hi(presets)
	lw	$2, %lo(presets)($2)
	sll	$4, $4, 2
	addu	T6, $2, $4
	addiu	fr, G, FR0
	lw	th, 0(G)
	lw	lim, 4(G)
	lui	base, %hi(lexmem)
	lw	base, %lo(lexmem)(base)
	lui	mask, 0x3F
	ori	mask, mask, 0xFFFC
	lui	st, %hi(st_)
	addiu	st, st, %lo(st_)
	lw	T7, 24(G)			# want
# the entries of the level: which go on with a letter that is wanted
sets:	lw	u, 0(T6)
	nop
1:	addiu	T6, T6, 8
	and	ms2, u, T7
	bnez	ms2, hit
	lw	cs2, -4(T6)
	nop
	and	ms2, cs2, T7
	beqz	ms2, 1b
	lw	u, 0(T6)
	b	hit2
	nop
hit:	addiu	T6, T6, -4
	move	cs2, u
hit2:	addiu	V, cs2, 1			# all bits: the level's end
	beqz	V, done
	lw	q, 132(G)
	sw	T6, 128(G)
	lui	V, %hi(presets)
	lw	V, %lo(presets)(V)
	lui	B_, %hi(prerest)
	lw	B_, %lo(prerest)(B_)
	subu	V, T6, V
	addiu	V, V, -4
	sll	V, V, 2
	addu	A, B_, V			# the entry
	lbu	V, 6(A)
	lbu	T5, 13(q)
	sll	V, V, 3
	addu	t, st, V
	bnez	T5, 2f
	move	s, ms2
	lw	V, 4(t)
	nop
	and	s, s, V
	beqz	s, sets
	nop
2:	sw	A, 16(G)
	lh	ms, 4(A)
	lw	a, 0(A)
	lh	wm, 28(G)
	lhu	V, 32(G)			# tiles on letter bonuses gain
	move	cs, $0
	beqz	V, node
	addiu	B_, G, 32
3:	addu	V, V, A
	lbu	V, 0(V)
	lw	C, 4(B_)
	addiu	B_, B_, 8
	sll	T5, V, 24
	bltz	T5, 4f				# a blank does not
	sll	V, V, 1
	addu	V, V, C
	lh	V, 0(V)
	nop
	addu	ms, ms, V
4:	lhu	V, 0(B_)
	nop
	bnez	V, 3b
	nop
# a list, from square q on
node:	lbu	V, 13(q)
	lw	w, 0(a)
	bnez	V, tile
	addiu	a, a, 4
scan:	sllv	T5, s, w
	bltz	T5, found
	lw	T6, 0(a)
	bltz	w, up
	sllv	T5, s, T6
	bltz	T5, found2
	lw	w, 4(a)
	bgez	T6, scan
	addiu	a, a, 8
up:	addiu	T5, G, FR0
	beq	fr, T5, over
	addiu	fr, fr, -36
	lw	q, 0(fr)
	lw	a, 4(fr)
	lw	s, 8(fr)
	lw	ms, 12(fr)
	lw	cs, 16(fr)
	lw	wm, 20(fr)
	lw	t, 24(fr)
	lw	w, 28(fr)
	lw	m2, 32(fr)
next:	sltu	T5, lim, q			# one letter is done. m2: a blank may be it as well
	bnez	m2, blank
	nop
	bnez	T5, up
	nop
	beqz	s, up
	nop
	bltz	w, up
	lw	w, 0(a)
	b	scan
	addiu	a, a, 4
over:	addiu	fr, fr, 36
	lw	q, 132(G)
	lw	T6, 128(G)
	sltu	T5, lim, q
	beqz	T5, sets
	lw	T7, 24(G)
done:	lw	$16, 24($sp)
	lw	$17, 28($sp)
	lw	$18, 32($sp)
	lw	$19, 36($sp)
	lw	$20, 40($sp)
	lw	$21, 44($sp)
	lw	$22, 48($sp)
	lw	$23, 52($sp)
	lw	$30, 56($sp)
	lw	$31, 60($sp)
	lw	$28, 20($sp)
	jr	$31
	addiu	$sp, $sp, 64
found2:	addiu	a, a, 4
	move	w, T6
found:	andi	T7, w, 31
	lui	T5, 0x8000
	srlv	T5, T5, T7
	xor	s, s, T5			# one less to look for
	addu	T5, G, T7
	lbu	T5, 96(T5)
	lbu	T6, 3(t)
	lbu	m2, 96(G)
	and	T5, T5, T6
	beqz	T5, only
	and	m2, m2, T6
	lw	T6, 4(q)
	sll	V, T7, 1
	addu	T6, T6, V
	lh	V, 0(T6)
put:	sll	T5, T5, 1
	addu	T5, T5, G
	lhu	T5, HIB(T5)
	sb	T7, 14(q)
	addu	u, t, T5
	lh	A, 8(q)
	lbu	B_, 15(q)
	addu	ms2, ms, V
	addiu	B_, B_, -1
	bnez	B_, times
	move	wm2, wm
	bltz	A, 5f
	move	cs2, cs
	addu	A, A, V
	addu	cs2, cs, A
5:	andi	C, w, 32			# is it a word, and does it end here?
	beqz	C, kid
	lbu	B_, 29(q)
	mult	wm2, ms2
	bnez	B_, kid
	lh	A, 0(u)
	mflo	C
	addu	A, A, cs2
	addu	C, C, A
	slt	A, th, C
	beqz	A, kid
	lw	A, 8(G)
	nop
	sltu	A, q, A
	bnez	A, kid
	nop
	sw	u, 0(fr)			# the next frame's place, free yet
	sw	ms2, 4(fr)
	sw	cs2, 8(fr)
	sw	wm2, 12(fr)
	sw	m2, 16(fr)
	move	$4, q
	jal	record1
	move	$5, u
	lw	u, 0(fr)
	lw	ms2, 4(fr)
	lw	cs2, 8(fr)
	lw	wm2, 12(fr)
	lw	m2, 16(fr)
	lw	th, 0(G)
	lw	lim, 4(G)
	lui	base, %hi(lexmem)
	lw	base, %lo(lexmem)(base)
	lui	mask, 0x3F
	ori	mask, mask, 0xFFFC
	lui	st, %hi(st_)
	addiu	st, st, %lo(st_)
kid:	srl	A, w, 6
	and	A, A, mask
	beqz	A, next
	sltu	T5, q, lim
	beqz	T5, next
	lw	C, 16(q)
	lbu	B_, 29(q)
	addu	A, A, base
	bnez	B_, 6f
	lw	T5, 4(u)
	nop
	and	C, C, T5
	beqz	C, next
	nop
6:	bnez	m2, 7f				# if nothing is left to do here, the way back leads past this list
	nop
	beqz	s, 8f
	nop
	bltz	w, 8f
7:	sw	q, 0(fr)
	sw	a, 4(fr)
	sw	s, 8(fr)
	sw	ms, 12(fr)
	sw	cs, 16(fr)
	sw	wm, 20(fr)
	sw	t, 24(fr)
	sw	w, 28(fr)
	sw	m2, 32(fr)
	addiu	fr, fr, 36
8:	addiu	q, q, 16
	move	s, C
	move	ms, ms2
	move	cs, cs2
	move	wm, wm2
	move	t, u
	lw	w, 0(A)
	beqz	B_, scan
	addiu	a, A, 4
# a tile lies there
	move	V, B_
tile:	andi	V, V, 31
9:	andi	T5, w, 31
	beq	T5, V, 10f
	lh	T6, 10(q)
	bltz	w, up
	lw	w, 0(a)
	b	9b
	addiu	a, a, 4
10:	andi	C, w, 32
	beqz	C, 11f
	addu	ms, ms, T6
	lbu	B_, 29(q)
	mult	wm, ms
	bnez	B_, 11f
	lh	A, 0(t)
	mflo	C
	addu	A, A, cs
	addu	C, C, A
	slt	A, th, C
	beqz	A, 11f
	lw	A, 8(G)
	nop
	sltu	A, q, A
	bnez	A, 11f
	move	$4, q
	jal	record1
	move	$5, t
	lw	th, 0(G)
	lw	lim, 4(G)
	lui	base, %hi(lexmem)
	lw	base, %lo(lexmem)(base)
	lui	mask, 0x3F
	ori	mask, mask, 0xFFFC
	lui	st, %hi(st_)
	addiu	st, st, %lo(st_)
11:	srl	A, w, 6
	and	A, A, mask
	beqz	A, up
	sltu	T5, q, lim
	beqz	T5, up
	lbu	V, 29(q)
	addu	A, A, base
	lw	s, 16(q)
	addiu	q, q, 16
	lw	w, 0(A)
	bnez	V, tile
	addiu	a, A, 4
	lw	T5, 4(t)
	nop
	and	s, s, T5
	bnez	s, scan
	nop
	b	up
	nop
only:	beqz	m2, next			# the rack has it no more, but a blank
blank:	andi	T7, w, 31
	ori	T7, T7, 0x80
	move	T5, m2
	move	m2, $0
	b	put
	move	V, $0
# the first play's words, and any whose word multiplier changes
times:	move	cs2, cs
	mult	B_, wm				# B_: the square's multiplier less 1
	mflo	T5
	bltz	A, 5b
	addu	wm2, wm, T5
	addu	A, A, V
	mult	B_, A
	addu	cs2, cs, A
	mflo	T5
	b	5b
	addu	cs2, cs2, T5
