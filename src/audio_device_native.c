/* SPDX-License-Identifier: Unlicense AND MIT-0 */

/* The device negotiation follows miniaudio 0.11.26 by David Reid.
 * The upstream MIT-0 notice is in LICENSES/LICENSE.miniaudio. */
#include "audio_device_internal.h" /* IWYU pragma: keep */

#ifdef NATIVE_AUDIO
#  include <errno.h>
#  include <poll.h>
#  include <stdint.h>
#  include <stdlib.h>
#endif /* NATIVE_AUDIO */

#if defined(__OpenBSD__) || defined(AUDIO_USE_SNDIO)
#  include <sndio.h>

typedef struct {
  struct sio_hdl *handle;
  struct pollfd *descriptors;
  int descriptor_count;
  size_t partial_bytes;
} Sndio;

static void sndio_close(void *context) {
  Sndio *sndio = context;
  sio_close(sndio->handle);
  free(sndio->descriptors);
  free(sndio);
}

static bool sndio_start(void *context) {
  Sndio *sndio = context;
  sndio->partial_bytes = 0U;
  return sio_start(sndio->handle) != 0;
}

static bool sndio_stop(void *context) {
  Sndio *sndio = context;
  return sio_flush(sndio->handle) != 0;
}

static ssize_t sndio_available(void *context) {
  Sndio *sndio = context;
  if (sio_nfds(sndio->handle) > sndio->descriptor_count) {
    return -1;
  }
  const int count = sio_pollfd(sndio->handle, sndio->descriptors, POLLOUT);
  if (count <= 0) {
    return sio_eof(sndio->handle) ? -1 : 0;
  }
  const int result = poll(sndio->descriptors, (nfds_t)count, 0);
  if (result <= 0) {
    return result < 0 && errno != EINTR ? -1 : 0;
  }
  const int events = sio_revents(sndio->handle, sndio->descriptors);
  if ((events & (POLLHUP | POLLERR | POLLNVAL)) != 0) {
    return -1;
  }
  return (events & POLLOUT) != 0 ? AUDIO_BLOCK_FRAMES : 0;
}

static ssize_t sndio_write(void *context, const float *samples, size_t frames) {
  Sndio *sndio = context;
  int16_t converted[AUDIO_BLOCK_FRAMES * AUDIO_CHANNELS];
  const size_t frame_bytes = AUDIO_CHANNELS * sizeof(*converted);
  audio_pcm16(converted, samples, frames * AUDIO_CHANNELS);
  const unsigned char *bytes = (const unsigned char *)converted;
  const size_t written =
      sio_write(sndio->handle,
                bytes + sndio->partial_bytes,
                (frames * frame_bytes) - sndio->partial_bytes);
  if (written == 0U && sio_eof(sndio->handle)) {
    return -1;
  }
  const size_t accepted = sndio->partial_bytes + written;
  sndio->partial_bytes = accepted % frame_bytes;
  return (ssize_t)(accepted / frame_bytes);
}

static bool open_sndio(AudioDriver *driver, const AudioOutput *output) {
  /* Use the platform ABI and let sndiod handle the hardware format. */
  struct sio_hdl *handle = sio_open(SIO_DEVANY, SIO_PLAY, 1);
  if (handle == NULL) {
    return false;
  }
  enum { PCM_BITS = 16, BUFFER_BLOCKS = 3 };
  struct sio_par format;
  sio_initpar(&format);
  format.bits = PCM_BITS;
  format.bps = sizeof(int16_t);
  format.sig = 1U;
  format.le = SIO_LE_NATIVE;
  format.pchan = AUDIO_CHANNELS;
  format.rate = output->sample_rate;
  format.appbufsz = BUFFER_BLOCKS * AUDIO_BLOCK_FRAMES;
  if (!sio_setpar(handle, &format) || !sio_getpar(handle, &format) ||
      format.bits != PCM_BITS || format.bps != sizeof(int16_t) ||
      format.sig != 1U || format.le != SIO_LE_NATIVE ||
      format.pchan != AUDIO_CHANNELS || format.rate == 0U) {
    sio_close(handle);
    return false;
  }
  Sndio *sndio = calloc(1U, sizeof(*sndio));
  if (sndio == NULL) {
    sio_close(handle);
    return false;
  }
  sndio->handle = handle;
  sndio->descriptor_count = sio_nfds(handle);
  if (sndio->descriptor_count <= 0) {
    sndio_close(sndio);
    return false;
  }
  sndio->descriptors =
      calloc((size_t)sndio->descriptor_count, sizeof(*sndio->descriptors));
  if (sndio->descriptors == NULL) {
    sndio_close(sndio);
    return false;
  }
  *driver = (AudioDriver){.name = "sndio",
                          .context = sndio,
                          .sample_rate = format.rate,
                          .buffer_frames = format.bufsz,
                          .start = sndio_start,
                          .stop = sndio_stop,
                          .available = sndio_available,
                          .write = sndio_write,
                          .close = sndio_close};
  return true;
}
#endif /* defined(__OpenBSD__) || defined(AUDIO_USE_SNDIO) */

#if defined(AUDIO4) || defined(OSS)
#  include <sys/ioctl.h>
#  include <fcntl.h>
#  include <string.h>
#  include <unistd.h>
#  include "platform.h"
#  ifdef AUDIO4
#    include <sys/audioio.h>
#  else
#    include <sys/soundcard.h>
#  endif /* AUDIO4 */

typedef struct {
  int descriptor;
  unsigned int sample_rate;
  size_t partial_bytes;
} NativeAudio;

static bool native_stop(void *context) {
  NativeAudio *native = context;
#  ifdef __OpenBSD__
  const bool stopped = ioctl(native->descriptor, AUDIO_STOP, 0) == 0;
  (void)close(native->descriptor);
  native->descriptor = -1;
  return stopped;
#  elif defined(__NetBSD__)
  return ioctl(native->descriptor, AUDIO_FLUSH, 0) == 0;
#  else
  return ioctl(native->descriptor, SNDCTL_DSP_RESET, 0) == 0;
#  endif /* __OpenBSD__ */
}

static void native_close(void *context) {
  NativeAudio *native = context;
  if (native->descriptor >= 0) {
    (void)close(native->descriptor);
  }
  free(native);
}

static ssize_t native_available(void *context) {
  NativeAudio *native = context;
  struct pollfd descriptor = {.fd = native->descriptor, .events = POLLOUT};
  const int result = poll(&descriptor, 1, 0);
  if (result < 0) {
    return errno == EINTR ? 0 : -1;
  }
  if ((descriptor.revents & (POLLHUP | POLLERR | POLLNVAL)) != 0) {
    return -1;
  }
  return (descriptor.revents & POLLOUT) != 0 ? AUDIO_BLOCK_FRAMES : 0;
}

static ssize_t
native_write(void *context, const float *samples, size_t frames) {
  NativeAudio *native = context;
  int16_t converted[AUDIO_BLOCK_FRAMES * AUDIO_CHANNELS];
  const size_t frame_bytes = AUDIO_CHANNELS * sizeof(*converted);
  audio_pcm16(converted, samples, frames * AUDIO_CHANNELS);
  const unsigned char *bytes = (const unsigned char *)converted;
  const ssize_t written = write(native->descriptor,
                                bytes + native->partial_bytes,
                                (frames * frame_bytes) - native->partial_bytes);
  if (written < 0) {
    return errno == EINTR || errno == EAGAIN ? 0 : -1;
  }
  const size_t accepted = native->partial_bytes + (size_t)written;
  native->partial_bytes = accepted % frame_bytes;
  return (ssize_t)(accepted / frame_bytes);
}

static bool configure_native(int descriptor,
                             AudioDriver *driver,
                             unsigned int sample_rate) {
  enum { PCM_BITS = 16 };
#  ifdef __OpenBSD__
  const unsigned int little_endian = audio_little_endian() ? 1U : 0U;
  struct audio_swpar format;
  AUDIO_INITPAR(&format);
  format.bits = PCM_BITS;
  format.bps = sizeof(int16_t);
  format.sig = 1U;
  format.le = little_endian;
  format.pchan = AUDIO_CHANNELS;
  format.rate = sample_rate;
  if (ioctl(descriptor, AUDIO_SETPAR, &format) != 0 ||
      ioctl(descriptor, AUDIO_GETPAR, &format) != 0 ||
      format.bits != PCM_BITS || format.bps != sizeof(int16_t) ||
      format.sig != 1U || format.le != little_endian ||
      format.pchan != AUDIO_CHANNELS || format.rate == 0U) {
    return false;
  }
  driver->sample_rate = format.rate;
  driver->buffer_frames = format.nblks * (unsigned long)format.round;
#  elif defined(__NetBSD__)
  audio_info_t info;
  AUDIO_INITINFO(&info);
  info.play.sample_rate = sample_rate;
  info.play.channels = AUDIO_CHANNELS;
  info.play.precision = PCM_BITS;
  info.play.encoding = AUDIO_ENCODING_SLINEAR;
  if (ioctl(descriptor, AUDIO_SETINFO, &info) != 0 ||
      ioctl(descriptor, AUDIO_GETINFO, &info) != 0 ||
      info.play.channels != AUDIO_CHANNELS || info.play.precision != PCM_BITS ||
      info.play.encoding != AUDIO_ENCODING_SLINEAR ||
      info.play.sample_rate == 0U) {
    return false;
  }
  driver->sample_rate = info.play.sample_rate;
  driver->buffer_frames =
      info.play.buffer_size / (AUDIO_CHANNELS * sizeof(int16_t));
#  else
  const int encoding = audio_little_endian() ? AFMT_S16_LE : AFMT_S16_BE;
  int format = encoding;
  int channels = AUDIO_CHANNELS;
  int rate = (int)sample_rate;
  if (ioctl(descriptor, SNDCTL_DSP_SETFMT, &format) != 0 ||
      format != encoding ||
      ioctl(descriptor, SNDCTL_DSP_CHANNELS, &channels) != 0 ||
      channels != AUDIO_CHANNELS ||
      ioctl(descriptor, SNDCTL_DSP_SPEED, &rate) != 0 || rate <= 0) {
    return false;
  }
  driver->sample_rate = (unsigned int)rate;
  audio_buf_info space = {0};
  if (ioctl(descriptor, SNDCTL_DSP_GETOSPACE, &space) == 0 && space.bytes > 0) {
    driver->buffer_frames =
        (unsigned int)space.bytes / (AUDIO_CHANNELS * sizeof(int16_t));
  }
#  endif /* __OpenBSD__ */
  return true;
}

static int open_native_fd(void) {
#  ifdef AUDIO4
  const char *first = "/dev/audio";
  const char *second = "/dev/audio0";
#  else
  const char *first = "/dev/dsp";
  const char *second = "/dev/dsp0";
#  endif /* AUDIO4 */
  const int descriptor = open_close_on_exec(first, O_WRONLY | O_NONBLOCK, 0);
  return descriptor < 0 ? open_close_on_exec(second, O_WRONLY | O_NONBLOCK, 0)
                        : descriptor;
}

static bool native_start(void *context) {
  NativeAudio *native = context;
  native->partial_bytes = 0U;
#  ifdef __OpenBSD__
  /* AUDIO_STOP leaves the descriptor paused even after writes resume. */
  if (native->descriptor < 0) {
    const int descriptor = open_native_fd();
    if (descriptor < 0) {
      return false;
    }
    AudioDriver reopened = {0};
    if (!configure_native(descriptor, &reopened, native->sample_rate) ||
        reopened.sample_rate != native->sample_rate) {
      (void)close(descriptor);
      return false;
    }
    native->descriptor = descriptor;
  }
#  endif /* __OpenBSD__ */
  return true;
}

static bool open_bsd_audio(AudioDriver *driver, const AudioOutput *output) {
#  ifdef AUDIO4
  const char *name = "audio(4)";
#  else
  const char *name = "OSS";
#  endif /* AUDIO4 */
  const int descriptor = open_native_fd();
  if (descriptor < 0) {
    return false;
  }
  AudioDriver opened = {.name = name, .buffer_frames = AUDIO_BLOCK_FRAMES};
  if (!configure_native(descriptor, &opened, output->sample_rate)) {
    (void)close(descriptor);
    return false;
  }
  NativeAudio *native = calloc(1U, sizeof(*native));
  if (native == NULL) {
    (void)close(descriptor);
    return false;
  }
  native->descriptor = descriptor;
  native->sample_rate = opened.sample_rate;
  opened.context = native;
  opened.start = native_start;
  opened.stop = native_stop;
  opened.available = native_available;
  opened.write = native_write;
  opened.close = native_close;
  *driver = opened;
  return true;
}
#endif /* defined(AUDIO4) || defined(OSS) */

#ifdef NATIVE_AUDIO
bool open_native_audio(AudioDriver *driver, const AudioOutput *output) {
#  if defined(__OpenBSD__) || defined(AUDIO_USE_SNDIO)
  if (open_sndio(driver, output)) {
    return true;
  }
#  endif /* defined(__OpenBSD__) || defined(AUDIO_USE_SNDIO) */
#  if defined(AUDIO4) || defined(OSS)
  return open_bsd_audio(driver, output);
#  else
  return false;
#  endif /* defined(AUDIO4) || defined(OSS) */
}
#endif /* NATIVE_AUDIO */
