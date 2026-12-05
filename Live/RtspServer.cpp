#include "RtspServer.h"
#include "RtspConnection.h"
#include "../Base/Log.h"

RtspServer* RtspServer::createNew(UsageEnvironment* env, MediaSessionManager* sessMgr, Ipv4Address& addr) {

    return new RtspServer(env, sessMgr,addr);
}
RtspServer::RtspServer(UsageEnvironment* env, MediaSessionManager* sessMgr, Ipv4Address& addr) :
        mSessMgr(sessMgr),
        mEnv(env),
        mAddr(addr),
        mListen(false)
{

    mFd = sockets::createTcpSock();
    sockets::setReuseAddr(mFd, 1);
    if (!sockets::bind(mFd, addr.getIp(), mAddr.getPort())) {
        return;
    }

    LOGI("rtsp://%s:%d fd=%d",addr.getIp().data(),addr.getPort(), mFd);

    mAcceptIOEvent = IOEvent::createNew(mFd, this);
    mAcceptIOEvent->setReadCallback(readCallback);//设置回调的socket可读 函数指针
    mAcceptIOEvent->enableReadHandling();

    mCloseTriggerEvent = TriggerEvent::createNew(this);
    mCloseTriggerEvent->setTriggerCallback(cbCloseConnect);//设置回调的关闭连接 函数指针

}

RtspServer::~RtspServer()
{
    if (mListen)
        mEnv->scheduler()->removeIOEvent(mAcceptIOEvent);

    delete mAcceptIOEvent;
    delete mCloseTriggerEvent;

    sockets::close(mFd);
}


//开始监听，加入事件循环
void RtspServer::start(){
    LOGI("");
    mListen = true;
    sockets::listen(mFd, 60);
    mEnv->scheduler()->addIOEvent(mAcceptIOEvent);//把监听事件交给调度器，最终进入 SelectPoller。从此，`select()` 就会关注监听 socket 是否可读。对监听 socket 而言，这意味着可以尝试 `accept()` 接受连接。
}

void RtspServer::readCallback(void* arg) {
    RtspServer* rtspServer = (RtspServer*)arg;
    rtspServer->handleRead();

}

void RtspServer::handleRead() {
    int clientFd = sockets::accept(mFd);
    if (clientFd < 0)
    {
        LOGE("handleRead error,clientFd=%d",clientFd);
        return;
    }
    RtspConnection* conn = RtspConnection::createNew(this, clientFd);//每个客户端拥有自己的 `RtspConnection`。
    conn->setDisConnectCallback(RtspServer::cbDisConnect, this);// 当你检测到断开时，调用这个函数，并把服务器地址和你的 clientFd 传回来。
    mConnMap.insert(std::make_pair(clientFd, conn));//服务器以后就可以通过 clientFd 找到并删除它

}
//断开通知来自 `TcpConnection`
void RtspServer::cbDisConnect(void* arg, int clientFd) {
    RtspServer* server = (RtspServer*)arg;

    server->handleDisConnect(clientFd);
}

void RtspServer::handleDisConnect(int clientFd) {
 
    std::lock_guard <std::mutex> lck(mMtx);
    mDisConnList.push_back(clientFd);//1. 把这个 fd 放进待清理列表。

    mEnv->scheduler()->addTriggerEvent(mCloseTriggerEvent);//2. 把清理事件加入调度器。

}

void RtspServer::cbCloseConnect(void* arg) {
    RtspServer* server = (RtspServer*)arg;
    server->handleCloseConnect();
}
void RtspServer::handleCloseConnect() {

    std::lock_guard <std::mutex> lck(mMtx);

    for (std::vector<int>::iterator it = mDisConnList.begin(); it != mDisConnList.end(); ++it) {

        int clientFd = *it;
        std::map<int, RtspConnection*>::iterator _it = mConnMap.find(clientFd);
        assert(_it != mConnMap.end());
        delete _it->second;//销毁指针指向的对象
        mConnMap.erase(clientFd);//删除容器中的记录
    }

    mDisConnList.clear();



}