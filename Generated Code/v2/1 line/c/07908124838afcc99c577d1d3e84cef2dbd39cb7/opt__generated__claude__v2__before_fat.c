void get_fat(FAT_ENTRY * entry, void *fat, uint32_t cluster, DOS_FS * fs)
{
    unsigned char *ptr;

    switch (fs->fat_bits) {
    case 12:
        ptr = &((unsigned char *)fat)[cluster * 3 / 2];
        entry->value = 0xfff & (cluster & 1 ? (ptr[0] >> 4) | (ptr[1] << 4) :
                (ptr[0] | ptr[1] << 8));
        break;
    case 16:
        entry->value = le16toh(((uint16_t *)fat)[cluster]);
        break;
    case 32:
        {
            uint32_t e = le32toh(((uint32_t *)fat)[cluster]);
            entry->value = e & 0x0fffffff;
            entry->reserved = e >> 28;
        }
        break;
    default:
        die("Bad FAT entry size: %d bits.", fs->fat_bits);
    }
}

void read_fat(DOS_FS * fs)
{
    uint64_t eff_size;
    uint64_t alloc_size;
    uint32_t i;
    void *first, *second = NULL;
    int first_ok, second_ok;
    uint32_t total_num_clusters;

    if (fs->fat)
        free(fs->fat);
    if (fs->cluster_owner)
        free(fs->cluster_owner);
    fs->fat = NULL;
    fs->cluster_owner = NULL;

    total_num_clusters = fs->clusters + 2UL;
    eff_size = ((uint64_t)total_num_clusters * fs->fat_bits + 7) / 8;

    if (fs->fat_bits != 12)
        alloc_size = eff_size;
    else
        alloc_size = ((uint64_t)total_num_clusters * 12 + 23) / 24 * 3;

    if (alloc_size > UINT32_MAX)
        die("FAT too large");

    first = alloc((size_t)alloc_size);
    fs_read(fs->fat_start, (size_t)eff_size, first);
    if (fs->nfats > 1) {
        second = alloc((size_t)alloc_size);
        fs_read(fs->fat_start + fs->fat_size, (size_t)eff_size, second);
    }
    if (second && memcmp(first, second, (size_t)eff_size) != 0) {
        FAT_ENTRY first_media, second_media;
        get_fat(&first_media, first, 0, fs);
        get_fat(&second_media, second, 0, fs);
        first_ok = (first_media.value & FAT_EXTD(fs)) == FAT_EXTD(fs);
        second_ok = (second_media.value & FAT_EXTD(fs)) == FAT_EXTD(fs);
        if (first_ok && !second_ok) {
            printf("FATs differ - using first FAT.\n");
            fs_write(fs->fat_start + fs->fat_size, (size_t)eff_size, first);
        }
        if (!first_ok && second_ok) {
            printf("FATs differ - using second FAT.\n");
            fs_write(fs->fat_start, (size_t)eff_size, second);
            memcpy(first, second, (size_t)eff_size);
        }
        if (first_ok && second_ok) {
            if (interactive) {
                printf("FATs differ but appear to be intact. Use which FAT ?\n"
                       "1) Use first FAT\n2) Use second FAT\n");
                if (get_key("12", "?") == '1') {
                    fs_write(fs->fat_start + fs->fat_size, (size_t)eff_size, first);
                } else {
                    fs_write(fs->fat_start, (size_t)eff_size, second);
                    memcpy(first, second, (size_t)eff_size);
                }
            } else {
                printf("FATs differ but appear to be intact. Using first "
                       "FAT.\n");
                fs_write(fs->fat_start + fs->fat_size, (size_t)eff_size, first);
            }
        }
        if (!first_ok && !second_ok) {
            printf("Both FATs appear to be corrupt. Giving up.\n");
            exit(1);
        }
    }
    if (second) {
        free(second);
    }
    fs->fat = (unsigned char *)first;

    fs->cluster_owner = alloc(total_num_clusters * sizeof(DOS_FILE *));
    memset(fs->cluster_owner, 0, (total_num_clusters * sizeof(DOS_FILE *)));

    for (i = 2; i < fs->clusters + 2; i++) {
        FAT_ENTRY curEntry;
        get_fat(&curEntry, fs->fat, i, fs);
        if (curEntry.value == 1) {
            printf("Cluster %lu out of range (1). Setting to EOF.\n", (unsigned long)(i - 2));
            set_fat(fs, i, -1);
        }
        if (curEntry.value >= fs->clusters + 2 &&
            (curEntry.value < FAT_MIN_BAD(fs))) {
            printf("Cluster %lu out of range (%lu > %lu). Setting to EOF.\n",
                   (unsigned long)(i - 2), (unsigned long)curEntry.value, (unsigned long)(fs->clusters + 2 - 1));
            set_fat(fs, i, -1);
        }
    }
}
