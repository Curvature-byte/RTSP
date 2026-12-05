#include "EventScheduler.h"
#include "SocketsOps.h"
#include "SelectPoller.h"
//#include "PollPoller.h"
//#include "EPollPoller.h"
#include "../Base/Log.h"

#ifndef WIN32
#include <sys/eventfd.h>
#endif // !WIN32

EventScheduler* EventScheduler::createNew(PollerType type)
{
    if (type != POLLER_SELECT && type != POLLER_POLL && type != POLLER_EPOLL)
        return NULL;

    return new EventScheduler(type);
}

EventScheduler::EventScheduler(PollerType type) : mQuit(false) {

#ifdef WIN32
    WSADATA wdSockMsg;//这是一个结构体
    int s = WSAStartup(MAKEWORD(2, 2), &wdSockMsg);//打开一个套接字

    if (0 != s)
    {
        switch (s)
        {
        case WSASYSNOTREADY: {
            LOGE("重启电脑，或者检查网络库");
            break;
        }
        case WSAVERNOTSUPPORTED: {
            LOGE("请更新网络库");
            break;
        }
        case WSAEINPROGRESS: {
            LOGE("请重新启动");
            break;
        }
        case WSAEPROCLIM: {
            LOGE("请关闭不必要的软件，以确保有足够的网络资源"); break;
            }
        }
    }

    if (2 != HIBYTE(wdSockMsg.wVersion) || 2 != LOBYTE(wdSockMsg.wVersion))
    {
        LOGE("网络库版本错误");
        return;
    }
#endif // WIN32


    switch (type) {

        case POLLER_SELECT:
            mPoller = SelectPoller::createNew();
            break;

            //case POLLER_POLL:
            //    mPoller = PollPoller::createNew();
            //    break;

            //case POLLER_EPOLL:
            //    mPoller = EPollPoller::createNew();
            //    break;

        default:
            _exit(-1);
            break;
    }
    mTimerManager = TimerManager::createNew(this);//WIN系统的定时器回调由子线程托管，非WIN系统则通过select网络模型。这里this需要获取 Poller，把定时器的 fd 注册进去。

}

EventScheduler::~EventScheduler()
{

    delete mTimerManager;
    delete mPoller;

#ifdef WIN32
    WSACleanup();
#endif // WIN32

}

bool EventScheduler::addTriggerEvent(TriggerEvent* event)//它不关注 fd，也不登记时间，只把事件指针加入容器
{
    mTriggerEvents.push_back(event);

    return true;
}

Timer::TimerId EventScheduler::addTimedEventRunAfater(TimerEvent* event, Timer::TimeInterval delay)
{
    Timer::Timestamp timestamp = Timer::getCurTime();
    timestamp += delay;

    return mTimerManager->addTimer(event, timestamp, 0);//三个参数分别表示：执行哪个事件、第一次何时执行、之后是否按周期重复
}

Timer::TimerId EventScheduler::addTimedEventRunAt(TimerEvent* event, Timer::Timestamp when)
{
    return mTimerManager->addTimer(event, when, 0);
}

Timer::TimerId EventScheduler::addTimedEventRunEvery(TimerEvent* event, Timer::TimeInterval interval)
{
    Timer::Timestamp timestamp = Timer::getCurTime();
    timestamp += interval;

    return mTimerManager->addTimer(event, timestamp, interval);
}

bool EventScheduler::removeTimedEvent(Timer::TimerId timerId)
{
    return mTimerManager->removeTimer(timerId);
}

bool EventScheduler::addIOEvent(IOEvent* event)
{
    return mPoller->addIOEvent(event);
}

bool EventScheduler::updateIOEvent(IOEvent* event)
{
    return mPoller->updateIOEvent(event);
}

bool EventScheduler::removeIOEvent(IOEvent* event)
{
    return mPoller->removeIOEvent(event);
}
//传入的 IOEvent 可以暂时理解为：一个 fd + 对这个 fd 关注哪些事件 + 事件发生后调用哪些函数  + 回调参数
void EventScheduler::loop() {

#ifdef WIN32
    std::thread([](EventScheduler* sch) {
        while (!sch->mQuit) {
            if (sch->mTimerManagerReadCallback) {
                sch->mTimerManagerReadCallback(sch->mTimerManagerArg);
            }
        }
        }, this).detach();
#endif // WIN32

    while (!mQuit) {
        handleTriggerEvents();
        mPoller->handleEvent();
    }
}

void EventScheduler::handleTriggerEvents()
{
    if (!mTriggerEvents.empty())
    {
        for (std::vector<TriggerEvent*>::iterator it = mTriggerEvents.begin();
             it != mTriggerEvents.end(); ++it)
        {
            (*it)->handleEvent();
        }

        mTriggerEvents.clear();
    }
}

Poller* EventScheduler::poller() {
    return mPoller;
}
void EventScheduler::setTimerManagerReadCallback(EventCallback cb, void* arg)
{
    mTimerManagerReadCallback = cb;
    mTimerManagerArg = arg;
}
