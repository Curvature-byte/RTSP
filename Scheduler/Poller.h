#ifndef BXC_RTSPSERVER_POLLER_H
#define BXC_RTSPSERVER_POLLER_H
#include <map>
#include "Event.h"

class Poller
{
public:
    virtual ~Poller();

    virtual bool addIOEvent(IOEvent* event) = 0;//注册一个事件
    virtual bool updateIOEvent(IOEvent* event) = 0;// 更新关注的事件
    virtual bool removeIOEvent(IOEvent* event) = 0;// 取消注册
    virtual void handleEvent() = 0;// 等待就绪，并分发回调


protected:
    Poller();

protected:
    typedef std::map<int, IOEvent*> IOEventMap;
    IOEventMap mEventMap;// key: fd, value: IOEvent*,它保存的是：fd → 对应的 IOEvent 对象


};
#endif //BXC_RTSPSERVER_POLLER_H