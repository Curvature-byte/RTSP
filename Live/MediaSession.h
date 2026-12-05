#ifndef BXC_RTSPSERVER_MEDIASESSION_H
#define BXC_RTSPSERVER_MEDIASESSION_H
#include <string>
#include <list>

#include "RtpInstance.h"
#include "Sink.h"

#define MEDIA_MAX_TRACK_NUM 2

class MediaSession
{
public:
    enum TrackId
    {
        TrackIdNone = -1,
        TrackId0    = 0,
        TrackId1    = 1,
    };

    static MediaSession* createNew(std::string sessionName);
    explicit MediaSession(const std::string& sessionName);
    ~MediaSession();

public:

    std::string name() const { return mSessionName; }
    std::string generateSDPDescription();
    bool addSink(MediaSession::TrackId trackId, Sink* sink);// �������������� 接上产生 RTP 包的一端

    bool addRtpInstance(MediaSession::TrackId trackId, RtpInstance* rtpInstance);// ��������������把客户端这个接收端接上，接上接收 RTP 包的一端
    bool removeRtpInstance(RtpInstance* rtpInstance);// ɾ������������


    bool startMulticast();
    bool isStartMulticast();
    std::string getMulticastDestAddr() const { return mMulticastAddr; }
    uint16_t getMulticastDestRtpPort(TrackId trackId);

private:
    class Track {
    public:
        Sink* mSink;//这一条轨道的 RTP 包从哪里来
        int mTrackId;
        bool mIsAlive;// 这条轨道是否已配置使用
        std::list<RtpInstance*> mRtpInstances;//这些 RTP 包要发给谁
    };

    Track* getTrack(MediaSession::TrackId trackId);
   
    static void sendPacketCallback(void* arg1, void* arg2, void* packet,Sink::PacketType packetType);
    void handleSendRtpPacket(MediaSession::Track* tarck, RtpPacket* rtpPacket);



private:
    std::string mSessionName;//保存资源名
    std::string mSdp;//生成后缓存的 SDP
    Track mTracks[MEDIA_MAX_TRACK_NUM];
    bool mIsStartMulticast;
    std::string mMulticastAddr;
    RtpInstance* mMulticastRtpInstances[MEDIA_MAX_TRACK_NUM];
    RtcpInstance* mMulticastRtcpInstances[MEDIA_MAX_TRACK_NUM];
};
#endif //BXC_RTSPSERVER_MEDIASESSION_H