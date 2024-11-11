#define FORMAT(fmt) "%s: %d: " fmt, __func__, __LINE__
#define pr_fmt(fmt) KBUILD_MODNAME ": " FORMAT(fmt)

#include <linux/file.h>
#include <linux/fs.h>
#include <linux/list.h>
#include <linux/math64.h>
#include <linux/mm.h>
#include <linux/mutex.h>
#include <linux/poll.h>
#include <linux/slab.h>
#include <linux/sched.h>
#include <linux/types.h>
#include <linux/uio.h>
#include <linux/uaccess.h>
#include <linux/module.h>
#include <sound/core.h>
#include <sound/initval.h>
#include <sound/compress_params.h>
#include <sound/compress_offload.h>
#include <sound/compress_driver.h>

static DEFINE_MUTEX(device_mutex);

struct snd_compr_file {
    unsigned long caps;
    struct snd_compr_stream stream;
};

static int snd_compr_open(struct inode *inode, struct file *f)
{
    struct snd_compr *compr;
    struct snd_compr_file *data;
    struct snd_compr_runtime *runtime;
    enum snd_compr_direction dirn;
    int maj = imajor(inode);
    int ret;

    if ((f->f_flags & O_ACCMODE) == O_WRONLY)
        dirn = SND_COMPRESS_PLAYBACK;
    else if ((f->f_flags & O_ACCMODE) == O_RDONLY)
        dirn = SND_COMPRESS_CAPTURE;
    else
        return -EINVAL;

    if (maj == snd_major)
        compr = snd_lookup_minor_data(iminor(inode),
                    SNDRV_DEVICE_TYPE_COMPRESS);
    else
        return -EBADFD;

    if (compr == NULL) {
        pr_err("no device data!!!\n");
        return -ENODEV;
    }

    if (dirn != compr->direction) {
        pr_err("this device doesn't support this direction\n");
        snd_card_unref(compr->card);
        return -EINVAL;
    }

    data = kzalloc(sizeof(*data), GFP_KERNEL);
    if (!data) {
        snd_card_unref(compr->card);
        return -ENOMEM;
    }
    data->stream.ops = compr->ops;
    data->stream.direction = dirn;
    data->stream.private_data = compr->private_data;
    data->stream.device = compr;
    runtime = kzalloc(sizeof(*runtime), GFP_KERNEL);
    if (!runtime) {
        kfree(data);
        snd_card_unref(compr->card);
        return -ENOMEM;
    }
    runtime->state = SNDRV_PCM_STATE_OPEN;
    init_waitqueue_head(&runtime->sleep);
    data->stream.runtime = runtime;
    f->private_data = (void *)data;
    mutex_lock(&compr->lock);
    ret = compr->ops->open(&data->stream);
    mutex_unlock(&compr->lock);
    if (ret) {
        kfree(runtime);
        kfree(data);
    }
    snd_card_unref(compr->card);
    return ret;
}

static int snd_compr_free(struct inode *inode, struct file *f)
{
    struct snd_compr_file *data = f->private_data;
    struct snd_compr_runtime *runtime = data->stream.runtime;

    switch (runtime->state) {
    case SNDRV_PCM_STATE_RUNNING:
    case SNDRV_PCM_STATE_DRAINING:
    case SNDRV_PCM_STATE_PAUSED:
        data->stream.ops->trigger(&data->stream, SNDRV_PCM_TRIGGER_STOP);
        break;
    default:
        break;
    }

    data->stream.ops->free(&data->stream);
    kfree(data->stream.runtime->buffer);
    kfree(data->stream.runtime);
    kfree(data);
    return 0;
}

static ssize_t snd_compr_write(struct file *f, const char __user *buf,
        size_t count, loff_t *offset)
{
    struct snd_compr_file *data = f->private_data;
    struct snd_compr_stream *stream;
    size_t avail;
    int retval;

    if (snd_BUG_ON(!data))
        return -EFAULT;

    stream = &data->stream;
    mutex_lock(&stream->device->lock);
    if (stream->runtime->state != SNDRV_PCM_STATE_SETUP &&
            stream->runtime->state != SNDRV_PCM_STATE_RUNNING) {
        mutex_unlock(&stream->device->lock);
        return -EBADFD;
    }

    avail = snd_compr_get_avail(stream);
    pr_debug("avail returned %ld\n", (unsigned long)avail);
    if (avail > count)
        avail = count;

    if (stream->ops->copy) {
        char __user* cbuf = (char __user*)buf;
        retval = stream->ops->copy(stream, cbuf, avail);
    } else {
        retval = snd_compr_write_data(stream, buf, avail);
    }
    if (retval > 0)
        stream->runtime->total_bytes_available += retval;

    if (stream->runtime->state == SNDRV_PCM_STATE_SETUP) {
        stream->runtime->state = SNDRV_PCM_STATE_PREPARED;
        pr_debug("stream prepared, Houston we are good to go\n");
    }

    mutex_unlock(&stream->device->lock);
    return retval;
}

static ssize_t snd_compr_read(struct file *f, char __user *buf,
        size_t count, loff_t *offset)
{
    struct snd_compr_file *data = f->private_data;
    struct snd_compr_stream *stream;
    size_t avail;
    int retval;

    if (snd_BUG_ON(!data))
        return -EFAULT;

    stream = &data->stream;
    mutex_lock(&stream->device->lock);

    switch (stream->runtime->state) {
    case SNDRV_PCM_STATE_OPEN:
    case SNDRV_PCM_STATE_PREPARED:
    case SNDRV_PCM_STATE_XRUN:
    case SNDRV_PCM_STATE_SUSPENDED:
    case SNDRV_PCM_STATE_DISCONNECTED:
        retval = -EBADFD;
        goto out;
    }

    avail = snd_compr_get_avail(stream);
    pr_debug("avail returned %ld\n", (unsigned long)avail);
    if (avail > count)
        avail = count;

    if (stream->ops->copy) {
        retval = stream->ops->copy(stream, buf, avail);
    } else {
        retval = -ENXIO;
        goto out;
    }
    if (retval > 0)
        stream->runtime->total_bytes_transferred += retval;

out:
    mutex_unlock(&stream->device->lock);
    return retval;
}

static const struct file_operations snd_compr_file_ops = {
        .owner =    THIS_MODULE,
        .open =     snd_compr_open,
        .release =  snd_compr_free,
        .write =    snd_compr_write,
        .read =     snd_compr_read,
        .unlocked_ioctl = snd_compr_ioctl,
        .mmap =     snd_compr_mmap,
        .poll =     snd_compr_poll,
};

// ... (rest of the code remains unchanged)
