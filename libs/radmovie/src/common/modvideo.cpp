// This Source Code Form is subject to the terms of the Mozilla Public
// License, v. 2.0. https://mozilla.org/MPL/2.0/
// Video texture lifecycle adapted from hit-and-run-linux's binkvideotexture.cpp.
#include "modvideo.hpp"
#include <modstream.h>
#include <chrono>
#include <mutex>
#include <cstdio>
#include <cstring>
extern "C" {
#include <libavformat/avformat.h>
#include <libavcodec/avcodec.h>
#include <libswscale/swscale.h>
}
#include <p3d/texture.hpp>
#include <pddi/pddi.hpp>

namespace
{
int Read(void* user, uint8_t* bytes, int count)
{
    int got = int(static_cast<ModStream*>(user)->Read(bytes, 1, count));
    return got ? got : AVERROR_EOF;
}

int64_t Seek(void* user, int64_t offset, int whence)
{
    auto* s = static_cast<ModStream*>(user);
    whence &= ~AVSEEK_FORCE;
    return whence == AVSEEK_SIZE ? s->Size() : s->Seek(offset, whence);
}

void FreeIO(AVIOContext* io)
{
    delete static_cast<ModStream*>(io->opaque);
    av_freep(&io->buffer);
    avio_context_free(&io);
}
}

int OpenModVideo(AVFormatContext** context, const char* name, const char* fallback)
{
    SharModFile file{};
    const char* redirect = nullptr;
    int result = fallback ? shar_ModTakeResolved(name, &file, &redirect)
                          : shar_ModVfsResolve(name, &file, &redirect);
    if (result == SHAR_MOD_NONE && fallback)
        return avformat_open_input(context, fallback, nullptr, nullptr);
    if (result == SHAR_MOD_REDIRECT)
        result = shar_ModVfsResolve(redirect, &file, &redirect);
    if (result != SHAR_MOD_FILE) return AVERROR(ENOENT);
    auto* slice = new ModStream(file);
    auto* buffer = static_cast<uint8_t*>(av_malloc(32768));
    auto* io = buffer ? avio_alloc_context(buffer, 32768, 0, slice, Read, nullptr, Seek) : nullptr;
    if (!io)
    {
        delete slice;
        av_free(buffer);
        return AVERROR(ENOMEM);
    }
    if (!*context) *context = avformat_alloc_context();
    if (!*context || Seek(slice, 0, SEEK_SET) < 0)
    {
        FreeIO(io);
        return AVERROR(EIO);
    }
    (*context)->pb = io;
    (*context)->flags |= AVFMT_FLAG_CUSTOM_IO;
    int error = avformat_open_input(context, nullptr, nullptr, nullptr);
    if (error < 0) FreeIO(io);
    return error;
}

void CloseModVideo(AVFormatContext** context)
{
    if (!*context) return;
    AVIOContext* io = ((*context)->flags & AVFMT_FLAG_CUSTOM_IO) ? (*context)->pb : nullptr;
    avformat_close_input(context);
    if (io) FreeIO(io);
}

namespace
{
using Clock = std::chrono::steady_clock;
struct Video
{
    char* name = nullptr;
    AVFormatContext* input = nullptr;
    AVCodecContext* decoder = nullptr;
    AVPacket* packet = nullptr;
    AVFrame* frame = nullptr;
    SwsContext* scaler = nullptr;
    tTexture* texture = nullptr;
    int stream = -1;
    Clock::time_point next{};
    Clock::duration interval{};

    ~Video()
    {
        free(name);
        if (texture) texture->Release();
        sws_freeContext(scaler);
        av_packet_free(&packet);
        av_frame_free(&frame);
        avcodec_free_context(&decoder);
        CloseModVideo(&input);
    }

    bool Open(const char* path)
    {
        if (OpenModVideo(&input, path, nullptr) < 0 || avformat_find_stream_info(input, nullptr) < 0)
            return false;
        const AVCodec* codec = nullptr;
        stream = av_find_best_stream(input, AVMEDIA_TYPE_VIDEO, -1, -1, &codec, 0);
        if (stream < 0) return false;
        decoder = avcodec_alloc_context3(codec);
        if (!decoder || avcodec_parameters_to_context(decoder, input->streams[stream]->codecpar) < 0 ||
            avcodec_open2(decoder, codec, nullptr) < 0) return false;
        double fps = av_q2d(av_guess_frame_rate(input, input->streams[stream], nullptr));
        if (!(fps >= 1 && fps <= 120)) fps = 30;
        interval = std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1 / fps));
        name = strdup(path);
        packet = av_packet_alloc();
        frame = av_frame_alloc();
        texture = new tTexture;
        texture->AddRef();
        return name && packet && frame && texture->Create(decoder->width, decoder->height, 32, 8, 0,
                                                          PDDI_TEXTYPE_RGB, PDDI_USAGE_DYNAMIC);
    }

    void Update(Clock::time_point now)
    {
        if (now < next) return;
        next = next + interval < now ? now + interval : next + interval;
        for (int i = 0; i < 64; ++i)
        {
            int status = avcodec_receive_frame(decoder, frame);
            if (!status)
            {
                scaler = sws_getCachedContext(scaler, frame->width, frame->height, AVPixelFormat(frame->format),
                    decoder->width, decoder->height, AV_PIX_FMT_BGRA, SWS_BILINEAR, nullptr, nullptr, nullptr);
                if (!scaler) return;
                pddiLockInfo* lock = texture->Lock(0);
                if (!lock) return;
                uint8_t* pixels[4] = {static_cast<uint8_t*>(lock->bits)};
                int pitch[4] = {lock->pitch};
                sws_scale(scaler, frame->data, frame->linesize, 0, frame->height, pixels, pitch);
                texture->Unlock(0);
                return;
            }
            if (status == AVERROR_EOF)
            {
                if (av_seek_frame(input, stream, 0, AVSEEK_FLAG_BACKWARD) < 0) return;
                avcodec_flush_buffers(decoder);
                continue;
            }
            if (status != AVERROR(EAGAIN)) return;
            if (av_read_frame(input, packet) < 0) avcodec_send_packet(decoder, nullptr);
            else if (packet->stream_index == stream) avcodec_send_packet(decoder, packet);
            av_packet_unref(packet);
        }
    }
};
std::mutex videoLock;
Video* videos[32]{};
}

bool radMovieSetVideoTexture(pddiShader* shader, unsigned param, const char* path)
{
    std::lock_guard<std::mutex> guard(videoLock);
    Video** slot = nullptr;
    for (auto& video : videos)
    {
        if (!video) slot = &video;
        else if (!strcasecmp(path, video->name))
            return shader->SetTexture(param, video->texture->GetTexture());
    }
    if (!slot) return false;
    auto* video = new Video;
    if (!video->Open(path)) { delete video; return false; }
    *slot = video;
    video->Update(Clock::now());
    return shader->SetTexture(param, video->texture->GetTexture());
}

void radMovieUpdateVideoTextures()
{
    std::lock_guard<std::mutex> guard(videoLock);
    const auto now = Clock::now();
    for (auto& video : videos)
    {
        if (!video) continue;
        if (video->texture->GetTexture()->GetRefCount() <= 1)
        {
            delete video;
            video = nullptr;
        }
        else video->Update(now);
    }
}
