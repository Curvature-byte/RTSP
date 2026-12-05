#ifndef BXC_RTSPSERVER_TIMER_H
#define BXC_RTSPSERVER_TIMER_H
#include <map>
#include <stdint.h>

class EventScheduler;
class Poller;
class TimerEvent;
class IOEvent;
//一条定时任务记录,描述一项定时任务
class Timer
{
public:
    typedef uint32_t TimerId;
    typedef int64_t Timestamp; //ms
    typedef uint32_t TimeInterval; //ms

    ~Timer();

    static Timestamp getCurTime();// 获取当前系统启动以来的毫秒数
    static Timestamp getCurTimestamp();// 获取毫秒级时间戳（13位）

private:
    friend class TimerManager;
    Timer(TimerEvent* event, Timestamp timestamp, TimeInterval timeInterval, TimerId timerId);

private:
    bool handleEvent();
private:
    TimerEvent* mTimerEvent;// 指向发送一帧的事件
    Timestamp mTimestamp;// 下一次执行的时间点
    TimeInterval mTimeInterval;// 重复执行的间隔
    TimerId mTimerId;// 用来识别、移除任务

    bool mRepeat;
};

class TimerManager
{
public:
    static TimerManager* createNew(EventScheduler *scheduler);

    TimerManager(EventScheduler* scheduler);
    ~TimerManager();

    Timer::TimerId addTimer(TimerEvent* event, Timer::Timestamp timestamp,
                            Timer::TimeInterval timeInterval);
    bool removeTimer(Timer::TimerId timerId);

private:
    static void readCallback(void* arg);
    void handleRead();
    void modifyTimeout();


private:
    Poller* mPoller;
    std::map<Timer::TimerId, Timer> mTimers;//`mTimers` 按编号保存：1 → 视频任务；2 → 音频任务；3 → 另一项任务。它方便回答：> 编号为 2 的任务在哪里？
    std::multimap<Timer::Timestamp, Timer> mEvents;//`mEvents` 按到期时间排序：1023 → 音频任务；1040 → 视频任务；1040 → 另一项任务。它方便回答：> 下一项最早到期的任务是什么？
    uint32_t mLastTimerId;
#ifndef WIN32
    int mTimerFd;
    IOEvent* mTimerIOEvent;
#endif // !WIN32


};

#endif //BXC_RTSPSERVER_TIMER_H