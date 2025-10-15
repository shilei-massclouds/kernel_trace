// SPDX-License-Identifier: GPL-2.0-only
/*
 * linux/init/unikernel.c
 *
 * Support unikernel mode for linux.
 * Startup will perform these code and terminate.
 * Never reach user-mode process.
 */

#include <linux/fs.h>
#include <linux/delay.h>
#include <linux/reboot.h>

#include "internal.h"

static int test_basic(void)
{
    int ret;
    loff_t pos;
    char buf[256];
    struct file *f;

    printk("open for read ..\n");
    f = filp_open("last_file", O_RDONLY, 0);
    if (IS_ERR(f)) {
        printk("open 'last_file' err: %ld\n", PTR_ERR(f));
    }

    pos = 0;
    ret = kernel_read(f, buf, sizeof(buf), &pos);
    printk("%s: read [%d] '%s'\n", __func__, ret, strim(buf));

    printk("close ..\n");
    filp_close(f, 0);

    printk("open for write ..\n");
    f = filp_open("last_file", O_WRONLY, 0);
    if (IS_ERR(f)) {
        panic("bad file, err: %ld\n", PTR_ERR(f));
    }

    pos = 0;
    char wbuf[] = "hello";
    ret = kernel_write(f, wbuf, sizeof(wbuf), &pos);
    printk("%s: write [%d]\n", __func__, ret);

    printk("open for close ..\n");
    filp_close(f, 0);
    printk("open 'last_file' for write ok!\n");

#if 0
    printk("some files need to be write-back. wait for 10 seconds..\n");
    ssleep(10);
#endif
    return 0;
}

int do_unikernel(void)
{
    int ret;

    printk("##################################################\n");
    printk("\nUnikernel is starting ..\n\n");

    ret = test_basic();
    if (ret < 0) {
        panic("test basic failed");
    }

    printk("\nUnikernel prepares to exit ..\n\n");
    printk("##################################################\n");
    machine_power_off();
    return ret;
}

//////////////////////////////////////////////////////////////////
#if 0
static int test_mtd(void)
{
    int index = 1;
    struct block_device *dev;
    const struct address_space *aspace;

    printk("open for mtdblock ..\n");

    dev = blkdev_get_no_open(0x1f00000);
    if (dev == NULL || dev->bd_mapping == NULL) {
        panic("No block device!");
    }
    aspace = dev->bd_mapping;

    const struct address_space_operations *a_ops;
    if (aspace == NULL || aspace->a_ops == NULL) {
        panic("No bdev aspace!");
    }
    a_ops = aspace->a_ops;

    if (a_ops->read_folio == NULL) {
        panic("No 'read_folio'.");
    }

    struct folio *folio = folio_alloc(GFP_KERNEL, 0);
    if (folio == NULL) {
        panic("No page.");
    }
    folio->mapping = (struct address_space *) aspace;

    folio->index = index;
    __folio_set_locked(folio);

    int ret = a_ops->read_folio(NULL, folio);
    if (ret) {
        pr_err("Read block err: %d\n", ret);
        panic("Read error.");
    }
    ret = folio_wait_locked_killable(folio);
    if (ret) {
        panic("Wait unlocked error.");
    }
    if (!folio_test_uptodate(folio)) {
        panic("Not up_to_date.");
    }

    panic("Test MtdBlock Here!");
}
#endif
