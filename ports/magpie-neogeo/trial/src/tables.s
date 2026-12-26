    .section .tables, "a"
    .globl  lvs_csw, lvs_nwl
    .balign 4
lvs_csw: .incbin "snap/words/CSW24.lvs"
    .balign 4
lvs_nwl: .incbin "snap/words/NWL23.lvs"
