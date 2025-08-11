# Assembly file to embed ram_func.bin
.section .rodata
.global ram_func_image, ram_func_image_end
.p2align 3
ram_func_image:
.incbin "ram_func.bin"
ram_func_image_end: