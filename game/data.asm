.include "hdr.asm"
.include "data/poses.inc"
.include "data/stages.inc"

.section ".rofar" superfree
far_til: .incbin "data/far.til"
far_til_end:
.ends

.section ".rogfx" superfree
near_til: .incbin "data/near.til"
near_til_end:
stage_pal: .incbin "data/stage.pal"
near_map: .incbin "data/near.map"
far_map: .incbin "data/far.map"
fx_pal: .incbin "data/fx.pal"
fxset_pal: .incbin "data/fxset.pal"
hit_pal: .incbin "data/hit.pal"
.ends

.section ".rogfx2" superfree
fx_til: .incbin "data/fx.til"
fx_til_end:
box_til: .incbin "data/box.til"
box_pal: .incbin "data/box.pal"
hud_til: .incbin "data/hud.til"
hud_til_end:
hud_pal: .incbin "data/hud.pal"
chr_pal: .incbin "data/chr.pal"
chr2_pal: .incbin "data/chr2.pal"
.ends

.section ".rofxa" superfree
fxa_til: .incbin "data/fxa.til"
.ends

.section ".rofxb" superfree
fxb_til: .incbin "data/fxb.til"
.ends

.section ".rofxc" superfree
fxc_til: .incbin "data/fxc.til"
.ends

.section ".roface" superfree
face_pal: .incbin "data/face.pal"
sel_pal: .incbin "data/sel.pal"
dawn_pal: .incbin "data/dawn.pal"
sel_til: .incbin "data/sel.til"
sel_til_end:
face_kai_map: .incbin "data/face_kai.map"
face_dogan_map: .incbin "data/face_dogan.map"
face_misaki_map: .incbin "data/face_misaki.map"
face_akebi_map: .incbin "data/face_akebi.map"
face_soma_map: .incbin "data/face_soma.map"
face_raiga_map: .incbin "data/face_raiga.map"
face_hanul_map: .incbin "data/face_hanul.map"
face_jig_map: .incbin "data/face_jig.map"
face_gensai_map: .incbin "data/face_gensai.map"
face_yamato_map: .incbin "data/face_yamato.map"
face_kaji_map: .incbin "data/face_kaji.map"
face_baldur_map: .incbin "data/face_baldur.map"
face_mikado_map: .incbin "data/face_mikado.map"
.ends

.section ".roface2" superfree
face_kai_til: .incbin "data/face_kai.til"
face_kai_til_end:
face_dogan_til: .incbin "data/face_dogan.til"
face_dogan_til_end:
face_misaki_til: .incbin "data/face_misaki.til"
face_misaki_til_end:
face_akebi_til: .incbin "data/face_akebi.til"
face_akebi_til_end:
.ends

.section ".roface3" superfree
face_soma_til: .incbin "data/face_soma.til"
face_soma_til_end:
face_raiga_til: .incbin "data/face_raiga.til"
face_raiga_til_end:
face_hanul_til: .incbin "data/face_hanul.til"
face_hanul_til_end:
face_jig_til: .incbin "data/face_jig.til"
face_jig_til_end:
.ends

.section ".roface4" superfree
face_gensai_til: .incbin "data/face_gensai.til"
face_gensai_til_end:
face_yamato_til: .incbin "data/face_yamato.til"
face_yamato_til_end:
face_kaji_til: .incbin "data/face_kaji.til"
face_kaji_til_end:
face_baldur_til: .incbin "data/face_baldur.til"
face_baldur_til_end:
face_mikado_til: .incbin "data/face_mikado.til"
face_mikado_til_end:
.ends

.section ".rotitle" superfree ; 題名のロゴ
title_til: .incbin "data/title.til"
title_pal: .incbin "data/title.pal"
.ends

.section ".romap" superfree
map_til: .incbin "data/map.til"
map_til_end:
map_map: .incbin "data/map.map"
map_pal: .incbin "data/map.pal"
map_boss_yamato: .incbin "data/map_yamato.bin"
map_boss_kaji: .incbin "data/map_kaji.bin"
map_boss_baldur: .incbin "data/map_baldur.bin"
map_boss_mikado: .incbin "data/map_mikado.bin"
.ends

.include "res/vox.inc" ; キャラクターの声
