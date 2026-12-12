/* SPDX-License-Identifier: Unlicense */

#include "media.h"
#include <errno.h>
#include <libavcodec/avcodec.h>
#include <libavcodec/codec.h>
#include <libavcodec/codec_id.h>
#include <libavcodec/packet.h>
#include <libavfilter/avfilter.h>
#include <libavfilter/buffersink.h>
#include <libavfilter/buffersrc.h>
#include <libavfilter/version.h>
#include <libavformat/avformat.h>
#include <libavutil/avutil.h>
#include <libavutil/buffer.h>
#include <libavutil/channel_layout.h>
#include <libavutil/error.h>
#include <libavutil/frame.h>
#include <libavutil/mem.h>
#include <libavutil/pixfmt.h>
#include <libavutil/rational.h>
#include <libavutil/samplefmt.h>
#include <libavutil/version.h>
#include <libswresample/swresample.h>
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "config.h"
#include "error.h"
#include "support.h"
#include "utils.h"

#define HAVE_ALPHA_MODE                                                        \
  (LIBAVUTIL_VERSION_INT >= AV_VERSION_INT(60, 11, 100) &&                     \
   LIBAVFILTER_VERSION_INT >= AV_VERSION_INT(11, 8, 100))

struct MediaReader {
  AVFormatContext *format;
  AVCodecContext *codec;
  AVPacket *packet;
  AVFrame *decoded;
  AVFrame *filtered;
  AVFilterGraph *graph;
  AVFilterContext *source;
  AVFilterContext *sink;
  MediaImage lookahead;
  const char *filename;
  const ProgramOptions *video_args;
  AVRational time_base;
  int64_t start_time;
  int stream_index;
  int input_width;
  int input_height;
  int input_layout;
  enum AVColorSpace input_colorspace;
  enum AVColorRange input_range;
  unsigned int input_alpha_mode;
  size_t frame_index;
  bool draining;
};

static AppResult report_media_error(AppResult err,
                                    const char *operation,
                                    const char *filename,
                                    int result) {
  char message[AV_ERROR_MAX_STRING_SIZE] = {0};
  if (av_strerror(result, message, sizeof(message)) < 0) {
    report_error(
        err, "%s '%s' (FFmpeg error %d)", 0, operation, filename, result);
    return err;
  }
  report_error(err,
               "%s '%s': %s (FFmpeg error %d)",
               0,
               operation,
               filename,
               message,
               result);
  return err;
}

static AppResult open_format(const char *filename, AVFormatContext **format) {
  int result = avformat_open_input(format, filename, NULL, NULL);
  if (result < 0) {
    avformat_close_input(format);
    return report_media_error(APP_ERROR_VIDEO_OPEN_FAILED,
                              "Could not open media input",
                              filename,
                              result);
  }
  result = avformat_find_stream_info(*format, NULL);
  if (result < 0) {
    avformat_close_input(format);
    return report_media_error(APP_ERROR_VIDEO_OPEN_FAILED,
                              "Could not read media stream information in",
                              filename,
                              result);
  }
  return APP_SUCCESS;
}

static double stream_duration(const AVFormatContext *format,
                              const AVStream *stream) {
  if (stream->duration > 0) {
    return (double)stream->duration * av_q2d(stream->time_base);
  }
  return format->duration > 0 ? (double)format->duration / AV_TIME_BASE : 0.0;
}

AppResult probe_media(const char *filename, MediaInfo *info) {
  AVFormatContext *format = NULL;
  AppResult err = open_format(filename, &format);
  if (err) {
    return err;
  }

  int video_index =
      av_find_best_stream(format, AVMEDIA_TYPE_VIDEO, -1, -1, NULL, 0);
  if (video_index < 0) {
    avformat_close_input(&format);
    return report_media_error(APP_ERROR_MEDIA_STREAM_NOT_FOUND,
                              "Could not find a video stream in",
                              filename,
                              video_index);
  }

  const AVStream *video = format->streams[video_index];
  info->width = video->codecpar->width;
  info->height = video->codecpar->height;
  info->fps =
      av_q2d(av_guess_frame_rate(format, format->streams[video_index], NULL));
  info->duration = stream_duration(format, video);
  avformat_close_input(&format);
  return APP_SUCCESS;
}

void close_media(MediaReader **reader) {
  MediaReader *media = *reader;
  if (!media) {
    return;
  }
  av_packet_free(&media->packet);
  av_frame_free(&media->decoded);
  av_frame_free(&media->filtered);
  avfilter_graph_free(&media->graph);
  avcodec_free_context(&media->codec);
  avformat_close_input(&media->format);
  free(media);
  *reader = NULL;
}

static AppResult open_media_stream(const char *filename,
                                   enum AVMediaType stream_type,
                                   const ProgramOptions *video_args,
                                   MediaReader **reader) {
  MediaReader *media = calloc(1, sizeof(*media));
  if (!media) {
    report_error(APP_ERROR_MEMORY_ALLOCATION,
                 "Could not allocate a media reader for '%s'",
                 0,
                 filename);
    return APP_ERROR_MEMORY_ALLOCATION;
  }
  *reader = media;
  media->filename = filename;
  AppResult err = open_format(filename, &media->format);
  if (err) {
    return err;
  }
  const char *kind = stream_type == AVMEDIA_TYPE_AUDIO ? "audio" : "video";
  const AVCodec *codec = NULL;
  media->stream_index =
      av_find_best_stream(media->format, stream_type, -1, -1, &codec, 0);
  if (media->stream_index < 0 || !codec) {
    int result = media->stream_index < 0 ? media->stream_index
                                         : AVERROR_DECODER_NOT_FOUND;
    return report_media_error(
        APP_ERROR_MEDIA_STREAM_NOT_FOUND,
        stream_type == AVMEDIA_TYPE_AUDIO
            ? "Could not select a decodable audio stream in"
            : "Could not select a decodable video stream in",
        filename,
        result);
  }
  const AVStream *stream = media->format->streams[media->stream_index];
  media->time_base = stream->time_base;
  media->start_time = stream->start_time;
  media->codec = avcodec_alloc_context3(codec);
  media->packet = av_packet_alloc();
  media->decoded = av_frame_alloc();
  if (!media->codec || !media->packet || !media->decoded) {
    report_error(APP_ERROR_MEMORY_ALLOCATION,
                 "Could not allocate %s decoder buffers for '%s'",
                 0,
                 kind,
                 filename);
    return APP_ERROR_MEMORY_ALLOCATION;
  }
  media->codec->pkt_timebase = stream->time_base;
  int result = avcodec_parameters_to_context(media->codec, stream->codecpar);
  if (result < 0) {
    return report_media_error(APP_ERROR_MEDIA_DECODE,
                              "Could not copy codec parameters from",
                              filename,
                              result);
  }
  if (video_args && video_args->decode_threads != 0) {
    /* FFmpeg's MPEG-4 Part 2 decoder races when copying frame context. */
    media->codec->thread_count = codec->id == AV_CODEC_ID_MPEG4
                                     ? 1
                                     : MAX_VALUE(0, video_args->decode_threads);
  }
  result = avcodec_open2(media->codec, codec, NULL);
  if (result < 0) {
    char message[AV_ERROR_MAX_STRING_SIZE] = {0};
    (void)av_strerror(result, message, sizeof(message));
    report_error(
        APP_ERROR_MEDIA_DECODE,
        "Could not open %s decoder '%s' for '%s': %s (FFmpeg error %d)",
        0,
        kind,
        codec->name,
        filename,
        message,
        result);
    return APP_ERROR_MEDIA_DECODE;
  }
  return APP_SUCCESS;
}

AppResult open_media_video(const ProgramOptions *args, MediaReader **reader) {
  AppResult err =
      open_media_stream(args->filename, AVMEDIA_TYPE_VIDEO, args, reader);
  if (err) {
    close_media(reader);
    return err;
  }

  (*reader)->video_args = args;
  log_debug(args->debug && args->decode_threads != 0,
            "Video decoder threads: %d.",
            (*reader)->codec->thread_count);
  (*reader)->filtered = av_frame_alloc();
  if (!(*reader)->filtered) {
    close_media(reader);
    report_error(APP_ERROR_MEMORY_ALLOCATION,
                 "Could not allocate a filtered video frame for '%s'",
                 0,
                 args->filename);
    return APP_ERROR_MEMORY_ALLOCATION;
  }
  return APP_SUCCESS;
}

static int send_next_packet(MediaReader *media) {
  int result = 0;
  while ((result = av_read_frame(media->format, media->packet)) >= 0) {
    if (media->packet->stream_index == media->stream_index) {
      result = avcodec_send_packet(media->codec, media->packet);
      av_packet_unref(media->packet);
      return result;
    }
    av_packet_unref(media->packet);
  }

  if (result != AVERROR_EOF) {
    return result;
  }
  media->draining = true;
  return avcodec_send_packet(media->codec, NULL);
}

static int read_decoded(MediaReader *media) {
  for (;;) {
    int result = avcodec_receive_frame(media->codec, media->decoded);
    if (result != AVERROR(EAGAIN)) {
      return result;
    }
    if (media->draining) {
      return AVERROR_EOF;
    }
    result = send_next_packet(media);
    if (result < 0) {
      return result;
    }
  }
}

static void append_crop(StringBuffer *chain, const CropRect *crop) {
  if (crop->width > 0) {
    string_append_format(chain,
                         "crop=%d:%d:%d:%d:exact=1,",
                         crop->width,
                         crop->height,
                         crop->left,
                         crop->top);
  }
}

static void append_geometry_filters(StringBuffer *chain,
                                    const ProgramOptions *args) {
  append_crop(chain, &args->crop);
  if (args->rotation == QUARTER_TURN) {
    string_append(chain, "transpose=cclock,");
  } else if (args->rotation == HALF_TURN) {
    string_append(chain, "hflip,vflip,");
  } else if (args->rotation == THREE_QUARTER_TURN) {
    string_append(chain, "transpose=clock,");
  }
  if (args->mirror) {
    string_append(chain, "hflip,");
  }
}

static void append_equalizer(StringBuffer *chain, const ProgramOptions *args) {
  const char *const keys[] = {"contrast", "brightness", "saturation", "gamma"};
  const float values[] = {
      args->contrast, args->brightness, args->saturation, args->gamma};
  const float defaults[] = {1.0F, 0.0F, 1.0F, 1.0F};
  bool equalizer = false;
  for (size_t option = 0; option < (sizeof(keys) / sizeof((keys)[0]));
       option++) {
    if (fabsf(values[option] - defaults[option]) > PARAMETER_EPSILON) {
      char value[DECIMAL_BUFFER_SIZE];
      ascii_format_double(value, sizeof(value), 2, (double)values[option]);
      string_append_format(
          chain, "%s%s=%s", equalizer ? ":" : "eq=", keys[option], value);
      equalizer = true;
    }
  }
  if (equalizer) {
    string_append(chain, ",");
  }
}

static void append_fit_filter(StringBuffer *chain, const ProgramOptions *args) {
  if (args->fit == FIT_STRETCH) {
    return;
  }
  uint32_t width = args->width * (uint32_t)args->cell_px_w;
  uint32_t height = args->height * (uint32_t)args->cell_px_h;
  if (args->fit == FIT_COVER) {
    string_append_format(
        chain,
        ",crop=w='max(1,min(iw,ih*%u/%u))':h='max(1,min(ih,iw*%u/"
        "%u))':exact=1,scale=%u:%u",
        width,
        height,
        height,
        width,
        width,
        height);
  } else {
    string_append_format(
        chain,
        ",scale=w='max(1,min(%u,iw*%u/ih))':h='max(1,min(%u,ih*%u/"
        "iw))',pad=%u:%u:(ow-iw)/2:(oh-ih)/2:black",
        width,
        height,
        height,
        width,
        width,
        height);
  }
  string_append(chain, ",format=rgba");
}

char *video_filter_chain(const ProgramOptions *args) {
  StringBuffer *chain = string_new("");
  append_geometry_filters(chain, args);
  append_equalizer(chain, args);
  if (fabsf(args->hue) > PARAMETER_EPSILON) {
    char value[DECIMAL_BUFFER_SIZE];
    ascii_format_double(value, sizeof(value), 2, (double)args->hue);
    string_append_format(chain, "hue=h=%s,", value);
  }
  if (fabsf(args->sharpen) > PARAMETER_EPSILON) {
    char value[DECIMAL_BUFFER_SIZE];
    ascii_format_double(value, sizeof(value), 2, (double)args->sharpen);
    string_append_format(chain, "unsharp=5:5:%s,", value);
  }
  string_append(chain, "format=rgba");
  if (args->invert) {
    string_append(chain, ",negate");
  }
  append_fit_filter(chain, args);
  return string_release(chain, false);
}

static int connect_filters(MediaReader *media) {
  AVFilterInOut *inputs = avfilter_inout_alloc();
  AVFilterInOut *outputs = avfilter_inout_alloc();
  if (!inputs || !outputs) {
    avfilter_inout_free(&inputs);
    avfilter_inout_free(&outputs);
    return AVERROR(ENOMEM);
  }
  inputs->name = av_strdup("out");
  inputs->filter_ctx = media->sink;
  outputs->name = av_strdup("in");
  outputs->filter_ctx = media->source;
  char *chain = video_filter_chain(media->video_args);
  int err =
      avfilter_graph_parse_ptr(media->graph, chain, &inputs, &outputs, NULL);
  free(chain);
  avfilter_inout_free(&inputs);
  avfilter_inout_free(&outputs);
  return err < 0 ? err : avfilter_graph_config(media->graph, NULL);
}

static int prepare_filters(MediaReader *media) {
  const AVFrame *frame = media->decoded;
  unsigned int alpha_mode = 0;
#if HAVE_ALPHA_MODE
  alpha_mode = frame->alpha_mode;
#endif /* HAVE_ALPHA_MODE */
  if (media->graph && frame->width == media->input_width &&
      frame->height == media->input_height &&
      frame->format == media->input_layout &&
      frame->colorspace == media->input_colorspace &&
      frame->color_range == media->input_range &&
      alpha_mode == media->input_alpha_mode) {
    return 0;
  }
  avfilter_graph_free(&media->graph);
  media->graph = avfilter_graph_alloc();
  if (!media->graph) {
    return AVERROR(ENOMEM);
  }
  media->input_width = frame->width;
  media->input_height = frame->height;
  media->input_layout = frame->format;
  media->input_colorspace = frame->colorspace;
  media->input_range = frame->color_range;
  media->input_alpha_mode = alpha_mode;
  StringBuffer *params = string_new(NULL);
  string_append_format(
      params,
      "video_size=%dx%d:pix_fmt=%d:time_base=%d/%d:pixel_aspect=1/1",
      frame->width,
      frame->height,
      frame->format,
      media->time_base.num,
      media->time_base.den);
#if LIBAVFILTER_VERSION_INT >= AV_VERSION_INT(10, 0, 100)
  string_append_format(
      params, ":colorspace=%u:range=%u", frame->colorspace, frame->color_range);
#endif /* LIBAVFILTER_VERSION_INT >= AV_VERSION_INT(10, 0, 100) */
#if HAVE_ALPHA_MODE
  string_append_format(params, ":alpha_mode=%u", alpha_mode);
#endif /* HAVE_ALPHA_MODE */
  int err = avfilter_graph_create_filter(&media->source,
                                         avfilter_get_by_name("buffer"),
                                         "in",
                                         params->str,
                                         NULL,
                                         media->graph);
  string_release(params, true);
  if (err < 0) {
    return err;
  }
  err = avfilter_graph_create_filter(&media->sink,
                                     avfilter_get_by_name("buffersink"),
                                     "out",
                                     NULL,
                                     NULL,
                                     media->graph);
  return err < 0 ? err : connect_filters(media);
}

static double frame_seconds(MediaReader *reader, int64_t pts) {
  if (pts == AV_NOPTS_VALUE) {
    return (double)reader->frame_index / reader->video_args->native_fps;
  }
  if (reader->start_time == AV_NOPTS_VALUE) {
    reader->start_time = pts;
  }
  return fmax(0.0,
              ((double)pts - (double)reader->start_time) *
                  av_q2d(reader->time_base));
}

AppResult read_media_image(MediaReader *reader, MediaImage *image) {
  if (reader->lookahead.pixels) {
    *image = reader->lookahead;
    reader->lookahead = (MediaImage){0};
    return APP_SUCCESS;
  }
  int err = read_decoded(reader);
  if (err == AVERROR_EOF) {
    image->pixels = NULL;
    return APP_SUCCESS;
  }
  if (err < 0) {
    return report_media_error(APP_ERROR_MEDIA_DECODE,
                              "Could not decode a video frame from",
                              reader->filename,
                              err);
  }
  err = prepare_filters(reader);
  if (err < 0) {
    return report_media_error(APP_ERROR_MEDIA_FILTER,
                              "Could not configure video filters for",
                              reader->filename,
                              err);
  }
  int64_t pts = reader->decoded->best_effort_timestamp;
  av_frame_unref(reader->filtered);
  err = av_buffersrc_add_frame(reader->source, reader->decoded);
  if (err < 0) {
    return report_media_error(APP_ERROR_MEDIA_FILTER,
                              "Could not send a frame to the video filters for",
                              reader->filename,
                              err);
  }
  err = av_buffersink_get_frame(reader->sink, reader->filtered);
  if (err < 0) {
    return report_media_error(APP_ERROR_MEDIA_FILTER,
                              "Could not read a filtered video frame from",
                              reader->filename,
                              err);
  }
  if (reader->video_args->chroma || reader->video_args->alpha_threshold_set) {
    err = av_frame_make_writable(reader->filtered);
    if (err < 0) {
      return report_media_error(
          APP_ERROR_MEMORY_ALLOCATION,
          "Could not make a video frame writable for transparency in",
          reader->filename,
          err);
    }
  }
  const AVBufferRef *buffer = reader->filtered->buf[0];
  *image = (MediaImage){.pixels = reader->filtered->data[0],
                        .buffer_bytes = buffer ? buffer->size : 0,
                        .width = reader->filtered->width,
                        .height = reader->filtered->height,
                        .stride = reader->filtered->linesize[0],
                        .pts = frame_seconds(reader, pts)};
  reader->frame_index++;
  return APP_SUCCESS;
}

AppResult take_media_image(MediaReader *reader, MediaImage *image) {
  if (image->owner) {
    return APP_SUCCESS;
  }
  image->owner = av_frame_alloc();
  if (!image->owner) {
    report_error(APP_ERROR_MEMORY_ALLOCATION,
                 "Could not reserve video frame %zu from '%s' for caching",
                 0,
                 reader->frame_index,
                 reader->filename);
    return APP_ERROR_MEMORY_ALLOCATION;
  }
  av_frame_move_ref(image->owner, reader->filtered);
  return APP_SUCCESS;
}

void release_media_image(MediaImage *image) {
  av_frame_free(&image->owner);
}

static int seek_media_stream(MediaReader *reader, double seconds) {
  double offset = seconds / av_q2d(reader->time_base);
  double origin =
      reader->start_time == AV_NOPTS_VALUE ? 0.0 : (double)reader->start_time;
  if (offset + origin >= (double)INT64_MAX) {
    return AVERROR(ERANGE);
  }
  int result = av_seek_frame(reader->format,
                             reader->stream_index,
                             (int64_t)(offset + origin),
                             AVSEEK_FLAG_BACKWARD);
  if (result < 0) {
    return result;
  }
  avcodec_flush_buffers(reader->codec);
  reader->lookahead = (MediaImage){0};
  reader->draining = false;
  return 0;
}

AppResult seek_media_video(MediaReader *reader, double seconds) {
  int result = seek_media_stream(reader, seconds);
  if (result < 0) {
    char message[AV_ERROR_MAX_STRING_SIZE] = {0};
    (void)av_strerror(result, message, sizeof(message));
    report_error(APP_ERROR_MEDIA_SEEK,
                 "Could not seek to %.3f s in '%s': %s (FFmpeg error %d)",
                 0,
                 seconds,
                 reader->filename,
                 message,
                 result);
    return APP_ERROR_MEDIA_SEEK;
  }
  return APP_SUCCESS;
}

AppResult
read_media_at(MediaReader **reader, MediaImage *image, double seconds) {
  const ProgramOptions *args = (*reader)->video_args;
  if (seconds > 0.0 && (*reader)->start_time != AV_NOPTS_VALUE &&
      seek_media_stream(*reader, seconds) < 0) {
    log_debug(args->debug,
              "Seek to %.3f s in '%s' failed; retrying by decoding from the "
              "beginning",
              seconds,
              args->filename);
    close_media(reader);
    AppResult err = open_media_video(args, reader);
    if (err) {
      return err;
    }
  }

  const double timestamp_tolerance = 0.0000001;
  MediaImage previous = {0};
  AppResult err = read_media_image(*reader, image);
  while (!err && image->pixels && image->pts + timestamp_tolerance < seconds) {
    release_media_image(&previous);
    err = take_media_image(*reader, image);
    if (err) {
      break;
    }
    previous = *image;
    *image = (MediaImage){0};
    err = read_media_image(*reader, image);
  }
  if (!err && previous.pixels) {
    bool between_frames =
        image->pixels && image->pts > seconds + timestamp_tolerance;
    bool within_last =
        !image->pixels && (seconds < args->video_duration ||
                           seconds < previous.pts + (1.0 / args->native_fps));
    if (between_frames || within_last) {
      (*reader)->lookahead = *image;
      *image = previous;
      return APP_SUCCESS;
    }
  }
  release_media_image(&previous);
  return err;
}

static bool is_bar_pixel(const AVFrame *frame, int col, int row) {
  const uint8_t *pixel = frame->data[0] +
                         ((size_t)row * (size_t)frame->linesize[0]) +
                         ((size_t)col * 4);
  const uint8_t black_limit = 24;
  return pixel[0] <= black_limit && pixel[1] <= black_limit &&
         pixel[2] <= black_limit;
}

static bool is_content_line(const AVFrame *frame, int line, bool horizontal) {
  int extent = horizontal ? frame->width : frame->height;
  int pixels = 0;
  for (int position = 0; position < extent; position++) {
    if (!is_bar_pixel(frame,
                      horizontal ? position : line,
                      horizontal ? line : position)) {
      pixels++;
    }
  }
  const int content_percent = 100;
  return pixels > extent / content_percent;
}

static CropRect get_content_bounds(const AVFrame *frame) {
  int top = 0;
  int bottom = frame->height - 1;
  int left = 0;
  int right = frame->width - 1;
  while (top <= bottom && !is_content_line(frame, top, true)) {
    top++;
  }
  while (bottom > top && !is_content_line(frame, bottom, true)) {
    bottom--;
  }
  while (left <= right && !is_content_line(frame, left, false)) {
    left++;
  }
  while (right > left && !is_content_line(frame, right, false)) {
    right--;
  }
  return (CropRect){.width = right - left + 1,
                    .height = bottom - top + 1,
                    .left = left,
                    .top = top};
}

static void extend_crop(CropRect *crop, const CropRect *sample) {
  if (sample->width <= 0 || sample->height <= 0) {
    return;
  }
  if (crop->width == 0) {
    *crop = *sample;
    return;
  }
  int right = MAX_VALUE(crop->left + crop->width, sample->left + sample->width);
  int bottom =
      MAX_VALUE(crop->top + crop->height, sample->top + sample->height);
  crop->left = MIN_VALUE(crop->left, sample->left);
  crop->top = MIN_VALUE(crop->top, sample->top);
  crop->width = right - crop->left;
  crop->height = bottom - crop->top;
}

AppResult detect_media_crop(const ProgramOptions *args, CropRect *crop) {
  const int sample_count = 9;
  ProgramOptions original = {.filename = args->filename,
                             .native_fps = args->native_fps,
                             .decode_threads = args->decode_threads,
                             .debug = args->debug && args->decode_threads != 0,
                             .contrast = 1.0F,
                             .saturation = 1.0F,
                             .gamma = 1.0F};
  MediaReader *reader = NULL;
  AppResult err = open_media_video(&original, &reader);
  if (err) {
    return err;
  }
  double duration =
      fmax(0.0,
           stream_duration(reader->format,
                           reader->format->streams[reader->stream_index]) -
               args->clip_start);
  if (args->clip_duration > 0.0) {
    duration = duration > 0.0 ? fmin(duration, args->clip_duration)
                              : args->clip_duration;
  }
  for (int sample = 0; sample < sample_count; sample++) {
    double seconds =
        args->clip_start + ((duration * (double)sample) / (double)sample_count);
    MediaImage image = {0};
    err = read_media_at(&reader, &image, seconds);
    if (err || !image.pixels) {
      release_media_image(&image);
      break;
    }
    CropRect bounds =
        get_content_bounds(image.owner ? image.owner : reader->filtered);
    release_media_image(&image);
    extend_crop(crop, &bounds);
    if (duration <= 0.0) {
      break;
    }
  }
  if (!err && crop->width == 0) {
    const AVCodecContext *codec = reader->codec;
    *crop = (CropRect){.width = codec->width, .height = codec->height};
  }
  close_media(&reader);
  return err;
}

enum { K_OUTPUT_CHANNELS = 2 };

typedef struct AudioSelection {
  int64_t first;
  int64_t end;
  int64_t next;
  int64_t first_written;
  size_t written;
} AudioSelection;

static int save_audio_frames(FILE *output,
                             const uint8_t *buffer,
                             int frames,
                             AudioSelection *selection) {
  int64_t start = selection->next;
  int64_t end = start + frames;
  selection->next = end;
  int64_t first = MAX_VALUE(start, selection->first);
  int64_t limit = MIN_VALUE(end, selection->end);
  if (limit <= first) {
    return frames;
  }

  size_t stride = K_OUTPUT_CHANNELS * sizeof(float);
  size_t count = (size_t)(limit - first);
  size_t skip = (size_t)(first - start);
  if (fwrite(buffer + (skip * stride), stride, count, output) != count) {
    return AVERROR(errno != 0 ? errno : EIO);
  }
  if (selection->written == 0) {
    selection->first_written = first;
  }
  selection->written += count;
  return frames;
}

static int copy_audio_frames(SwrContext *converter,
                             const AVFrame *frame,
                             FILE *output,
                             AudioSelection *selection) {
  int count_in = frame ? frame->nb_samples : 0;
  int capacity = swr_get_out_samples(converter, count_in);
  if (capacity < 0) {
    return capacity;
  }
  if (capacity == 0) {
    return 0;
  }

  uint8_t *buffer =
      av_malloc_array((size_t)capacity, K_OUTPUT_CHANNELS * sizeof(float));
  if (!buffer) {
    return AVERROR(ENOMEM);
  }
  const uint8_t *input[AV_NUM_DATA_POINTERS] = {0};
  int result = 0;
  if (frame) {
    int planes = av_sample_fmt_is_planar((enum AVSampleFormat)frame->format)
                     ? frame->ch_layout.nb_channels
                     : 1;
    if (planes > AV_NUM_DATA_POINTERS) {
      av_free(buffer);
      return AVERROR(EINVAL);
    }
    for (int plane = 0; plane < planes; plane++) {
      input[plane] = frame->extended_data[plane];
    }
  }
  result =
      swr_convert(converter, &buffer, capacity, frame ? input : NULL, count_in);
  if (result > 0) {
    result = save_audio_frames(output, buffer, result, selection);
  }
  av_free(buffer);
  return result;
}

static double embedded_audio_offset(const MediaReader *reader) {
  int video_index =
      av_find_best_stream(reader->format, AVMEDIA_TYPE_VIDEO, -1, -1, NULL, 0);
  if (video_index < 0 || reader->start_time == AV_NOPTS_VALUE) {
    return 0.0;
  }
  const AVStream *video = reader->format->streams[video_index];
  if (video->start_time == AV_NOPTS_VALUE) {
    return 0.0;
  }
  double audio_start = (double)reader->start_time * av_q2d(reader->time_base);
  double video_start = (double)video->start_time * av_q2d(video->time_base);
  return audio_start - video_start;
}

static int64_t audio_sample_at(double seconds) {
  const double max_seconds = (double)INT64_MAX / (double)PCM_SAMPLE_RATE / 2.0;
  double safe = fmax(-max_seconds, fmin(seconds, max_seconds));
  double rounded = round(safe * (double)PCM_SAMPLE_RATE);
  return (int64_t)rounded;
}

static int64_t audio_frame_start(const MediaReader *reader) {
  int64_t pts = reader->decoded->best_effort_timestamp;
  if (pts == AV_NOPTS_VALUE || reader->start_time == AV_NOPTS_VALUE) {
    return 0;
  }
  double seconds =
      ((double)pts - (double)reader->start_time) * av_q2d(reader->time_base);
  return audio_sample_at(seconds);
}

static AppResult open_audio_range(const char *filename,
                                  const AudioRange *range,
                                  MediaReader **reader,
                                  double *offset) {
  AppResult err = open_media_stream(filename, AVMEDIA_TYPE_AUDIO, NULL, reader);
  if (err) {
    return err;
  }

  *offset =
      range && range->align_to_video ? embedded_audio_offset(*reader) : 0.0;
  const double seek_preroll = 1.0;
  double seek = range ? range->start - *offset - seek_preroll : 0.0;
  if (seek > 0.0 && (*reader)->start_time != AV_NOPTS_VALUE &&
      seek_media_stream(*reader, seek) < 0) {
    close_media(reader);
    err = open_media_stream(filename, AVMEDIA_TYPE_AUDIO, NULL, reader);
  }
  return err;
}

static int configure_audio_converter(SwrContext **converter,
                                     const AVCodecContext *codec) {
  AVChannelLayout stereo = AV_CHANNEL_LAYOUT_STEREO;
  int result = swr_alloc_set_opts2(converter,
                                   &stereo,
                                   AV_SAMPLE_FMT_FLT,
                                   PCM_SAMPLE_RATE,
                                   &codec->ch_layout,
                                   codec->sample_fmt,
                                   codec->sample_rate,
                                   0,
                                   NULL);
  return result < 0 ? result : swr_init(*converter);
}

static bool media_cancelled(const MediaCancellation *stop) {
  return stop != NULL && stop->requested(stop->context);
}

AppResult write_media_audio(const char *filename,
                            const AudioRange *range,
                            FILE *output,
                            size_t *sample_frames,
                            const MediaCancellation *stop,
                            double *track_offset) {
  MediaReader *reader = NULL;
  double offset = 0.0;
  AppResult err = open_audio_range(filename, range, &reader, &offset);
  if (err) {
    close_media(&reader);
    return err;
  }

  AudioSelection selection = {.first = INT64_MIN, .end = INT64_MAX};
  if (range) {
    selection.first = audio_sample_at(range->start - offset);
    selection.end = audio_sample_at((range->start + range->duration) - offset);
  }
  SwrContext *converter = NULL;
  int result = configure_audio_converter(&converter, reader->codec);

  const char *operation = "Could not configure stereo PCM conversion for";
  AppResult failure = APP_ERROR_MEDIA_RESAMPLE;
  bool first = true;
  if (result >= 0) {
    operation = "Could not decode audio from";
    failure = APP_ERROR_MEDIA_DECODE;
    while (!media_cancelled(stop) && selection.next < selection.end &&
           (result = read_decoded(reader)) >= 0) {
      if (first) {
        selection.next = audio_frame_start(reader);
        first = false;
      }
      if (selection.next >= selection.end) {
        break;
      }
      result =
          copy_audio_frames(converter, reader->decoded, output, &selection);
      if (result < 0) {
        operation = "Could not convert or cache audio samples from";
        failure = APP_ERROR_MEDIA_RESAMPLE;
        break;
      }
    }
  }
  if (result == AVERROR_EOF) {
    operation = "Could not flush converted audio samples from";
    failure = APP_ERROR_MEDIA_RESAMPLE;
    do {
      result = copy_audio_frames(converter, NULL, output, &selection);
    } while (result > 0 && selection.next < selection.end);
  }
  swr_free(&converter);
  close_media(&reader);
  *sample_frames = selection.written;
  if (track_offset) {
    double stored_seconds =
        (double)selection.first_written / (double)PCM_SAMPLE_RATE;
    *track_offset = offset + stored_seconds;
  }
  if (result < 0) {
    if (ferror(output)) {
      report_error(APP_ERROR_FILE_IO,
                   "Could not write PCM data from '%s' after %zu sample frames",
                   AVUNERROR(result),
                   filename,
                   selection.written);
      return APP_ERROR_FILE_IO;
    }
    return report_media_error(failure, operation, filename, result);
  }
  if (!range && selection.written == 0) {
    report_error(APP_ERROR_AV_STREAM_INFO,
                 "Audio input '%s' contained no decodable samples",
                 0,
                 filename);
    return APP_ERROR_AV_STREAM_INFO;
  }
  return APP_SUCCESS;
}

#undef HAVE_ALPHA_MODE /* HAVE_ALPHA_MODE */
