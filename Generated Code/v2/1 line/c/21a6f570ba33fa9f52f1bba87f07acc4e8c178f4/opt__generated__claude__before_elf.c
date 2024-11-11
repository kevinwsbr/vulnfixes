#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <r_types.h>
#include <r_util.h>
#include "elf.h"

#define ELF_STRING_LENGTH 128
#define GROWTH_FACTOR 1.5

static inline int __strnlen(const char *str, int len) {
    int l = 0;
    while (l < len && IS_PRINTABLE(*str)) {
        if (((ut8)*str) == 0xff) {
            break;
        }
        str++;
        l++;
    }
    return l;
}

static int handle_e_ident(ELFOBJ *bin) {
    return !strncmp((char *)bin->ehdr.e_ident, ELFMAG, SELFMAG) ||
           !strncmp((char *)bin->ehdr.e_ident, CGCMAG, SCGCMAG);
}

static int init_ehdr(ELFOBJ *bin) {
    ut8 e_ident[EI_NIDENT];
    ut8 ehdr[sizeof(Elf_(Ehdr))] = {0};
    int i, len;
    
    if (r_buf_read_at(bin->b, 0, e_ident, EI_NIDENT) != EI_NIDENT) {
        return false;
    }
    
    len = r_buf_read_at(bin->b, 0, ehdr, sizeof(Elf_(Ehdr)));
    if (len < 1) {
        return false;
    }
    
    memcpy(&bin->ehdr.e_ident, ehdr, 16);
    i = 16;
    bin->ehdr.e_type = READ16(ehdr, i);
    bin->ehdr.e_machine = READ16(ehdr, i);
    bin->ehdr.e_version = READ32(ehdr, i);
#if R_BIN_ELF64
    bin->ehdr.e_entry = READ64(ehdr, i);
    bin->ehdr.e_phoff = READ64(ehdr, i);
    bin->ehdr.e_shoff = READ64(ehdr, i);
#else
    bin->ehdr.e_entry = READ32(ehdr, i);
    bin->ehdr.e_phoff = READ32(ehdr, i);
    bin->ehdr.e_shoff = READ32(ehdr, i);
#endif
    bin->ehdr.e_flags = READ32(ehdr, i);
    bin->ehdr.e_ehsize = READ16(ehdr, i);
    bin->ehdr.e_phentsize = READ16(ehdr, i);
    bin->ehdr.e_phnum = READ16(ehdr, i);
    bin->ehdr.e_shentsize = READ16(ehdr, i);
    bin->ehdr.e_shnum = READ16(ehdr, i);
    bin->ehdr.e_shstrndx = READ16(ehdr, i);
    
    return handle_e_ident(bin);
}

static int init_phdr(ELFOBJ *bin) {
    ut32 phdr_size;
    ut8 *phdr = NULL;
    int i, j, len;
    
    if (!bin->ehdr.e_phnum) {
        return false;
    }
    
    if (bin->phdr) {
        return true;
    }
    
    if (!UT32_MUL(&phdr_size, (ut32)bin->ehdr.e_phnum, sizeof(Elf_(Phdr)))) {
        return false;
    }
    
    if (!phdr_size || phdr_size > bin->size || 
        bin->ehdr.e_phoff > bin->size ||
        bin->ehdr.e_phoff + phdr_size > bin->size) {
        return false;
    }
    
    phdr = calloc(phdr_size, 1);
    if (!phdr) {
        return false;
    }
    
    if (r_buf_read_at(bin->b, bin->ehdr.e_phoff, phdr, phdr_size) != phdr_size) {
        free(phdr);
        return false;
    }
    
    bin->phdr = calloc(bin->ehdr.e_phnum, sizeof(Elf_(Phdr)));
    if (!bin->phdr) {
        free(phdr);
        return false;
    }
    
    for (i = 0; i < bin->ehdr.e_phnum; i++) {
        j = 0;
        bin->phdr[i].p_type = READ32(phdr, j);
#if R_BIN_ELF64
        bin->phdr[i].p_flags = READ32(phdr, j);
        bin->phdr[i].p_offset = READ64(phdr, j);
        bin->phdr[i].p_vaddr = READ64(phdr, j);
        bin->phdr[i].p_paddr = READ64(phdr, j);
        bin->phdr[i].p_filesz = READ64(phdr, j);
        bin->phdr[i].p_memsz = READ64(phdr, j);
        bin->phdr[i].p_align = READ64(phdr, j);
#else
        bin->phdr[i].p_offset = READ32(phdr, j);
        bin->phdr[i].p_vaddr = READ32(phdr, j);
        bin->phdr[i].p_paddr = READ32(phdr, j);
        bin->phdr[i].p_filesz = READ32(phdr, j);
        bin->phdr[i].p_memsz = READ32(phdr, j);
        bin->phdr[i].p_flags = READ32(phdr, j);
        bin->phdr[i].p_align = READ32(phdr, j);
#endif
        phdr += sizeof(Elf_(Phdr));
    }
    
    free(phdr);
    return true;
}

static int init_shdr(ELFOBJ *bin) {
    ut32 shdr_size;
    ut8 *shdr = NULL;
    int i, j, len;
    
    if (!bin || bin->shdr) {
        return true;
    }
    
    if (!UT32_MUL(&shdr_size, bin->ehdr.e_shnum, sizeof(Elf_(Shdr)))) {
        return false;
    }
    
    if (shdr_size < 1 || shdr_size > bin->size || 
        bin->ehdr.e_shoff > bin->size ||
        bin->ehdr.e_shoff + shdr_size > bin->size) {
        return false;
    }
    
    shdr = calloc(shdr_size, 1);
    if (!shdr) {
        return false;
    }
    
    if (r_buf_read_at(bin->b, bin->ehdr.e_shoff, shdr, shdr_size) != shdr_size) {
        free(shdr);
        return false;
    }
    
    bin->shdr = calloc(bin->ehdr.e_shnum, sizeof(Elf_(Shdr)));
    if (!bin->shdr) {
        free(shdr);
        return false;
    }
    
    for (i = 0; i < bin->ehdr.e_shnum; i++) {
        j = 0;
        bin->shdr[i].sh_name = READ32(shdr, j);
        bin->shdr[i].sh_type = READ32(shdr, j);
#if R_BIN_ELF64
        bin->shdr[i].sh_flags = READ64(shdr, j);
        bin->shdr[i].sh_addr = READ64(shdr, j);
        bin->shdr[i].sh_offset = READ64(shdr, j);
        bin->shdr[i].sh_size = READ64(shdr, j);
        bin->shdr[i].sh_link = READ32(shdr, j);
        bin->shdr[i].sh_info = READ32(shdr, j);
        bin->shdr[i].sh_addralign = READ64(shdr, j);
        bin->shdr[i].sh_entsize = READ64(shdr, j);
#else
        bin->shdr[i].sh_flags = READ32(shdr, j);
        bin->shdr[i].sh_addr = READ32(shdr, j);
        bin->shdr[i].sh_offset = READ32(shdr, j);
        bin->shdr[i].sh_size = READ32(shdr, j);
        bin->shdr[i].sh_link = READ32(shdr, j);
        bin->shdr[i].sh_info = READ32(shdr, j);
        bin->shdr[i].sh_addralign = READ32(shdr, j);
        bin->shdr[i].sh_entsize = READ32(shdr, j);
#endif
        shdr += sizeof(Elf_(Shdr));
    }
    
    free(shdr);
    return true;
}

// Other functions omitted for brevity

