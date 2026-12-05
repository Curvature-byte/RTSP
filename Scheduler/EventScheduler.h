#ifndef BXC_RTSPSERVER_EVENTSCHEDULER_H
#define BXC_RTSPSERVER_EVENTSCHEDULER_H

#include <vector>
#include <queue>
#include <mutex>
#include <stdint.h>
#include "Timer.h"
#include "Event.h"
class Poller;

class EventScheduler
{
public:
    enum PollerType
    {
        POLLER_SELECT,
        POLLER_POLL,
        POLLER_EPOLL
    };
    static EventScheduler* createNew(PollerType type);//返回值类型就是 EventScheduler*（指向本类的指针）；PollerType 作为一种数据类型，外部传入枚举里面的三种类型

    explicit EventScheduler(PollerType type);//explicit 关键字的作用是禁止隐式类型转换，防止编译器在构造函数中进行隐式类型转换。
    virtual ~EventScheduler();
public:
    bool addTriggerEvent(TriggerEvent* event);//// 主动提交的事件
    // 定时事件
    Timer::TimerId addTimedEventRunAfater(TimerEvent* event, Timer::TimeInterval delay);
    Timer::TimerId addTimedEventRunAt(TimerEvent* event, Timer::Timestamp when);
    Timer::TimerId addTimedEventRunEvery(TimerEvent* event, Timer::TimeInterval interval);
    bool removeTimedEvent(Timer::TimerId timerId);
    // I/O 事件
    bool addIOEvent(IOEvent* event);
    bool updateIOEvent(IOEvent* event);
    bool removeIOEvent(IOEvent* event);

    void loop();
    //    void wakeup();
    Poller* poller();
    void setTimerManagerReadCallback(EventCallback cb, void* arg);

private:
    void handleTriggerEvents();

private:
    bool mQuit;
    Poller* mPoller;//等待 I/O 就绪，并执行对应回调
    TimerManager* mTimerManager;// 管理何时执行定时回调
    std::vector<TriggerEvent*> mTriggerEvents;//保存等待下一次处理的主动触发事件

    std::mutex mMtx;

    // WIN系统专用的定时器回调start
    EventCallback mTimerManagerReadCallback;// EventCallback 在 Event.h 中定义为：typedef void (*EventCallback)(void*);等价为：using EventCallback = void(*)(void* arg);
    void* mTimerManagerArg;
    // WIN系统专用的定时器回调end
};

#endif //BXC_RTSPSERVER_EVENTSCHEDULER_H