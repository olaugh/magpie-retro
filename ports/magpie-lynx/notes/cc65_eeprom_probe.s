 .export ptr1, addysp1, addysp, popa, popax,tmp1,tmp2,ptr2,tmp3
 .import _lynx_eeread_93c46, _lynx_eewrite_93c46
 .zeropage
ptr1: .res 2
ptr2: .res 2
tmp1: .res 1
tmp2: .res 1
tmp3: .res 1
 .code
addysp1:
addysp:
popa:
popax: rts
 .word _lynx_eeread_93c46, _lynx_eewrite_93c46
