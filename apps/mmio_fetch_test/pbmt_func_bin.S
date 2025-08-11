# Assembly file to embed pbmt_func.bin  
.section .rodata
.global pbmt_func_image, pbmt_func_image_end
.p2align 3
pbmt_func_image:
.incbin "pbmt_func.bin"
pbmt_func_image_end: