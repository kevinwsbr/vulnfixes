static int shmem_parse_options(char *options, struct shmem_sb_info *sbinfo,
			       bool remount)
{
	char *this_char, *value;
	uid_t uid;
	gid_t gid;

	while (options != NULL) {
		this_char = strsep(&options, ",");
		if (!this_char || !*this_char)
			continue;
		if ((value = strchr(this_char, '=')) != NULL)
			*value++ = 0;

		if (!strcmp(this_char, "size")) {
			unsigned long long size;
			if (!value || !*value)
				goto bad_val;
			size = memparse(value, &value);
			if (*value == '%') {
				size <<= PAGE_SHIFT;
				size *= totalram_pages;
				do_div(size, 100);
				value++;
			}
			if (*value)
				goto bad_val;
			sbinfo->max_blocks = DIV_ROUND_UP(size, PAGE_CACHE_SIZE);
		} else if (!strcmp(this_char, "nr_blocks")) {
			if (!value || !*value)
				goto bad_val;
			sbinfo->max_blocks = memparse(value, &value);
			if (*value)
				goto bad_val;
		} else if (!strcmp(this_char, "nr_inodes")) {
			if (!value || !*value)
				goto bad_val;
			sbinfo->max_inodes = memparse(value, &value);
			if (*value)
				goto bad_val;
		} else if (!strcmp(this_char, "mode")) {
			if (remount)
				continue;
			if (!value || !*value)
				goto bad_val;
			sbinfo->mode = simple_strtoul(value, &value, 8) & 07777;
			if (*value)
				goto bad_val;
		} else if (!strcmp(this_char, "uid")) {
			if (remount)
				continue;
			if (!value || !*value)
				goto bad_val;
			uid = simple_strtoul(value, &value, 0);
			if (*value)
				goto bad_val;
			sbinfo->uid = make_kuid(current_user_ns(), uid);
			if (!uid_valid(sbinfo->uid))
				goto bad_val;
		} else if (!strcmp(this_char, "gid")) {
			if (remount)
				continue;
			if (!value || !*value)
				goto bad_val;
			gid = simple_strtoul(value, &value, 0);
			if (*value)
				goto bad_val;
			sbinfo->gid = make_kgid(current_user_ns(), gid);
			if (!gid_valid(sbinfo->gid))
				goto bad_val;
		} else if (!strcmp(this_char, "mpol")) {
			if (!value || !*value)
				goto bad_val;
			if (mpol_parse_str(value, &sbinfo->mpol))
				goto bad_val;
		} else {
			printk(KERN_ERR "tmpfs: Bad mount option %s\n",
			       this_char);
			return 1;
		}
	}
	return 0;

bad_val:
	printk(KERN_ERR "tmpfs: Bad value '%s' for mount option '%s'\n",
	       value, this_char);
	return 1;
}
