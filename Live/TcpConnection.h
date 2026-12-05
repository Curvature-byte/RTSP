#ifndef BXC_RTSPSERVER_TCPCONNECTION_H
#define BXC_RTSPSERVER_TCPCONNECTION_H
#include "../Scheduler/UsageEnvironment.h"
#include "../Scheduler/Event.h"
#include "Buffer.h"

class TcpConnection
{
public:
    typedef void (*DisConnectCallback)(void*, int);

    TcpConnection(UsageEnvironment* env, int clientFd);
    virtual ~TcpConnection();

    void setDisConnectCallback(DisConnectCallback cb, void* arg);

protected:
    void enableReadHandling();
    void enableWriteHandling();
    void enableErrorHandling();
    void disableReadeHandling();
    void disableWriteHandling();
    void disableErrorHandling();

    void handleRead();//是普通成员函数，固定执行“读取数据”的流程
    virtual void handleReadBytes();//是虚函数，允许子类定义“收到数据后怎么处理”。
    virtual void handleWrite();
    virtual void handleError();

    void handleDisConnect();

private:
    static void readCallback(void* arg);
    static void writeCallback(void* arg);
    static void errorCallback(void* arg);

protected:
    UsageEnvironment* mEnv;//访问公共调度器
    int mClientFd;//当前客户端的 socket
    IOEvent* mClientIOEvent;//这个 socket 对应的IO事件对象
    DisConnectCallback mDisConnectCallback;//��RtspServerʵ�������������ʵ��ʱ�����õĻص�����
    void* mArg;
    Buffer mInputBuffer;//保存从客户端收到、等待解析的数据
    Buffer mOutBuffer;//保存准备发送的响应数据
    char mBuffer[2048];//供子类临时拼接 RTSP 响应文本
};

#endif //BXC_RTSPSERVER_TCPCONNECTION_H