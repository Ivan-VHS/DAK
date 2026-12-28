#include "duckmedia/duckmedia.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned audio_calls, video_calls, video_rgba_ok;
static uint64_t audio_frames_seen;

static dm_status audio_sink(void *ctx, const float *samples, uint32_t frames,
                            uint32_t rate, uint16_t channels) {
    (void)ctx;
    assert(samples && rate == 48000u && channels == 2u);
    audio_frames_seen += frames;
    ++audio_calls;
    return DM_OK;
}
static dm_status video_sink(void *ctx, const dm_frame *frame) {
    uint8_t *rgba = NULL; size_t size = 0u; uint32_t stride = 0u;
    (void)ctx;
    assert(frame->width == 2u && frame->height == 2u);
    assert(dm_frame_to_rgba(frame, &rgba, &size, &stride) == DM_OK);
    assert(size == 16u && stride == 8u);
    if (rgba[3] == 255u) ++video_rgba_ok;
    free(rgba); ++video_calls;
    return DM_OK;
}
static void test_wav_and_playback(void) {
    const char *path = "duckmedia-test.wav";
    float samples[16] = {0.0f,0.5f,-0.5f,0.25f,0.1f,-0.1f,0.9f,-0.9f,0,0,0.2f,-0.2f,0.3f,-0.3f,0.4f,-0.4f};
    dm_wav_writer *writer=NULL; dm_demuxer *demux=NULL; dm_stream_info info;
    dm_packet packet; dm_frame frame; dm_playback *playback=NULL;
    dm_playback_output output={NULL,audio_sink,NULL}; uint32_t processed=0u;
    assert(dm_wav_writer_open(path,48000u,2u,&writer)==DM_OK);
    assert(dm_wav_writer_write_f32(writer,samples,8u)==DM_OK);
    assert(dm_wav_writer_close(writer)==DM_OK);
    assert(dm_demuxer_open(path,&demux)==DM_OK);
    assert(dm_demuxer_get_info(demux,&info)==DM_OK);
    assert(info.kind==DM_MEDIA_AUDIO && info.duration_units==8u);
    assert(dm_demuxer_read(demux,&packet)==DM_OK);
    assert(dm_decode_packet(&info,&packet,&frame)==DM_OK);
    assert(frame.sample_count==8u && frame.channels==2u);
    assert(fabsf(((float*)frame.planes[0])[1]-0.5f)<0.001f);
    dm_frame_release(&frame); dm_packet_release(&packet); dm_demuxer_close(demux);
    demux=NULL; assert(dm_demuxer_open(path,&demux)==DM_OK);
    assert(dm_playback_create(demux,&output,&playback)==DM_OK);
    assert(dm_playback_start(playback)==DM_OK);
    assert(dm_playback_step(playback,4u,&processed)==DM_OK);
    assert(processed==1u && audio_calls==1u && audio_frames_seen==8u);
    assert(dm_playback_get_state(playback)==DM_PLAYBACK_EOF);
    assert(dm_playback_step(playback,4u,&processed)==DM_EOF);
    dm_playback_destroy(playback); assert(remove(path)==0);
}
static void write_y4m(const char *path) {
    FILE *f=fopen(path,"wb"); const unsigned char frame[6]={81u,81u,81u,81u,128u,128u};
    assert(f); assert(fputs("YUV4MPEG2 W2 H2 F25:1 Ip A1:1 C420jpeg\nFRAME\n",f)>=0);
    assert(fwrite(frame,1u,sizeof(frame),f)==sizeof(frame)); assert(fclose(f)==0);
}
static void test_y4m_and_playback(void) {
    const char *path="duckmedia-test.y4m"; dm_demuxer *demux=NULL;
    dm_stream_info info; dm_packet packet; dm_frame frame; dm_playback *playback=NULL;
    dm_playback_output output={NULL,NULL,video_sink}; uint32_t processed=0u;
    write_y4m(path); assert(dm_demuxer_open(path,&demux)==DM_OK);
    assert(dm_demuxer_get_info(demux,&info)==DM_OK);
    assert(info.kind==DM_MEDIA_VIDEO && info.fps_num==25u);
    assert(dm_demuxer_read(demux,&packet)==DM_OK);
    assert(dm_decode_packet(&info,&packet,&frame)==DM_OK && frame.pixel_format==DM_PIXFMT_YUV420P);
    dm_frame_release(&frame); dm_packet_release(&packet); dm_demuxer_close(demux);
    demux=NULL; assert(dm_demuxer_open(path,&demux)==DM_OK);
    assert(dm_playback_create(demux,&output,&playback)==DM_OK);
    assert(dm_playback_step(playback,1u,&processed)==DM_OK);
    assert(processed==1u && video_calls==1u && video_rgba_ok==1u);
    assert(dm_playback_step(playback,1u,&processed)==DM_EOF);
    dm_playback_destroy(playback); assert(remove(path)==0);
}
static void test_audio_ring_and_clock(void) {
    float samples[4]={0.25f,-0.5f,2.0f,-2.0f}, out[8]={0};
    float in[8]={1,2,3,4,5,6,7,8}, ring_out[8]={0};
    dm_audio_ring *ring=NULL; size_t frames=0u; dm_sync_clock *clock=NULL; int64_t now=0;
    assert(dm_audio_apply_gain(samples,4u,2.0f,1)==DM_OK);
    assert(samples[0]==0.5f && samples[2]==1.0f && samples[3]==-1.0f);
    assert(dm_audio_resample_linear(samples,2u,2u,24000u,48000u,out,8u,&frames)==DM_OK && frames==4u);
    assert(dm_audio_ring_create(2u,2u,&ring)==DM_OK);
    assert(dm_audio_ring_write(ring,in,3u)==2u && dm_audio_ring_available(ring)==2u);
    assert(dm_audio_ring_read(ring,ring_out,2u)==2u && ring_out[0]==1.0f && ring_out[3]==4.0f);
    dm_audio_ring_destroy(ring);
    assert(dm_sync_clock_create(&clock)==DM_OK);
    assert(dm_sync_clock_reset(clock,DM_CLOCK_EXTERNAL,1000000,5000000)==DM_OK);
    assert(dm_sync_clock_now(clock,6000000,&now)==DM_OK && now==2000000);
    assert(dm_sync_clock_set_rate(clock,2.0,6000000)==DM_OK);
    assert(dm_sync_clock_now(clock,6500000,&now)==DM_OK && now==3000000);
    assert(dm_sync_clock_set_paused(clock,1,6500000)==DM_OK);
    assert(dm_sync_clock_now(clock,9000000,&now)==DM_OK && now==3000000);
    dm_sync_clock_destroy(clock);
}
int main(void) {
    test_audio_ring_and_clock(); test_wav_and_playback(); test_y4m_and_playback();
    puts("DuckMedia native baseline: PASS"); return 0;
}
