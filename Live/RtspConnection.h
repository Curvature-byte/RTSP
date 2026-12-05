#ifndef BXC_RTSPSERVER_RTSPCONNECTION_H
#define BXC_RTSPSERVER_RTSPCONNECTION_H
#include <string>
#include <map>
#include "MediaSession.h"
#include "TcpConnection.h"


class RtspServer;
class RtspConnection : public TcpConnection
{
public:
    enum Method
    {
        OPTIONS, DESCRIBE, SETUP, PLAY, TEARDOWN,
        NONE,
    };
    /*
        enum Method
    {
        OPTIONS, DESCRIBE, ANNOUNCE, SETUP, PLAY, RECORD, PAUSE, GET_PARAMETER, TEARDOWN,
        NONE,
    };
    */
    static RtspConnection* createNew(RtspServer* rtspServer, int clientFd);

    RtspConnection(RtspServer* rtspServer, int clientFd);
    virtual ~RtspConnection();

protected:
    virtual void handleReadBytes();

private:
    bool parseRequest();
    bool parseRequest1(const char* begin, const char* end);
    bool parseRequest2(const char* begin, const char* end);

    bool parseCSeq(std::string& message);
    bool parseDescribe(std::string& message);
    bool parseSetup(std::string& message);
    bool parsePlay(std::string& message);

    bool handleCmdOption();
    bool handleCmdDescribe();
    bool handleCmdSetup();
    bool handleCmdPlay();
    bool handleCmdTeardown();

    int sendMessage(void* buf, int size);
    int sendMessage();

    bool createRtpRtcpOverUdp(MediaSession::TrackId trackId, std::string peerIp,
        uint16_t peerRtpPort, uint16_t peerRtcpPort);
    bool createRtpOverTcp(MediaSession::TrackId trackId, int sockfd, uint8_t rtpChannel);

    void handleRtpOverTcp();

private:
    //第二组：服务器与客户端信息
    RtspServer* mRtspServer;//通过服务器访问媒体资源管理器
    std::string mPeerIp;//客户端 IP，UDP 模式下需要向它发送媒体。
    //第一组：当前请求的信息
    Method mMethod;//mMethod = DESCRIBE
    std::string mUrl;//mUrl    = rtsp://127.0.0.1:8554/test
    std::string mSuffix;//mSuffix = test
    uint32_t mCSeq;//mCSeq   = 2
    std::string mStreamPrefix;// 数据流名称（作为拉流服务默认是track）


    uint16_t mPeerRtpPort;
    uint16_t mPeerRtcpPort;
   
    MediaSession::TrackId mTrackId;// 拉流setup请求时，当前的trackId
    RtpInstance* mRtpInstances[MEDIA_MAX_TRACK_NUM];
    RtcpInstance* mRtcpInstances[MEDIA_MAX_TRACK_NUM];
    
    int mSessionId;//当前实现为这个连接生成的 RTSP 会话标识
    bool mIsRtpOverTcp;
    uint8_t mRtpChannel;
 
};
#endif //BXC_RTSPSERVER_RTSPCONNECTION_H