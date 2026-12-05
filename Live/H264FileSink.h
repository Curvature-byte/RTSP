#ifndef BXC_RTSPSERVER_H264FILESINK_H
#define BXC_RTSPSERVER_H264FILESINK_H

#include <stdint.h>
#include "Sink.h"



class H264FileSink : public Sink
{
public:
    static H264FileSink* createNew(UsageEnvironment* env, MediaSource* mediaSource);

    H264FileSink(UsageEnvironment* env, MediaSource* mediaSource);
    virtual ~H264FileSink();
    virtual std::string getMediaDescription(uint16_t port);//生成 SDP 中的视频媒体行
    virtual std::string getAttribute();//生成 H.264 编码、时钟和帧率属性
    virtual void sendFrame(MediaFrame* frame);// 将源提供的 NALU 封装并交付发送
private:
    RtpPacket mRtpPacket;//反复使用的 RTP 包缓冲区
    int mClockRate;//RTP 时间戳的时钟频率
    int mFps;//从媒体源取得的帧率配置

};

#endif //BXC_RTSPSERVER_H264FILESINK_H