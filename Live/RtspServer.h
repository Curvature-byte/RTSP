#ifndef BXC_RTSPSERVER_RTSPSERVER_H
#define BXC_RTSPSERVER_RTSPSERVER_H
#include <mutex>
#include "../Scheduler/UsageEnvironment.h"
#include "../Scheduler/Event.h"
#include "MediaSession.h"
#include "InetAddress.h"
class MediaSessionManager;
class RtspConnection;
class RtspServer {

public:
    static RtspServer* createNew(UsageEnvironment* env,MediaSessionManager * sessMgr,Ipv4Address& addr);

    RtspServer(UsageEnvironment* env, MediaSessionManager* sessMgr,Ipv4Address& addr);
    ~RtspServer();

public:
    MediaSessionManager* mSessMgr;//保存可播放资源的信息，后面连接对象通过它查找客户端请求的资源。
    void start();//开始监听，将监听事件注册到调度器
    UsageEnvironment* env() const {
        return mEnv;
    }
private:
    static void readCallback(void*);
    void handleRead();
    static void cbDisConnect(void* arg, int clientFd);
    void handleDisConnect(int clientFd);
    static void cbCloseConnect(void* arg);
    void handleCloseConnect();

private:
    UsageEnvironment* mEnv;//用它访问之前读过的调度器
    int  mFd;               //监听 socket
    Ipv4Address mAddr;
    bool mListen;
    IOEvent* mAcceptIOEvent;//监听 socket 对应的读IO事件

    std::mutex mMtx; //互斥锁避免多线程同时访问 mConnMap 和 mDisConnList 导致数据不一致。

    std::map<int, RtspConnection*> mConnMap; // <clientFd,conn> 维护所有被创建的连接
    std::vector<int> mDisConnList;//所有被取消的连接 clientFd
    TriggerEvent* mCloseTriggerEvent;// 关闭连接的触发事件。就是安排稍后处理这个待清理列表。

};
#endif //BXC_RTSPSERVER_RTSPSERVER_H
