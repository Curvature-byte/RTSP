#ifndef BXC_RTSPSERVER_EVENT_H
#define BXC_RTSPSERVER_EVENT_H
typedef void (*EventCallback)(void*);//等价于 using EventCallback = void(*)(void* arg); // 定义一个函数指针类型，指向返回类型为 void，参数为 void* 的函数
// 保存回调函数和参数，等外部调用 handleEvent() 时，再执行回调
class TriggerEvent{
public:
    static TriggerEvent* createNew(void* arg);//工厂函数
    static TriggerEvent* createNew();

    TriggerEvent(void* arg);
    ~TriggerEvent();

    void setArg(void* arg) { mArg = arg; }
    void setTriggerCallback(EventCallback cb) { mTriggerCallback = cb; }
    void handleEvent();

private:
    void* mArg;
    EventCallback mTriggerCallback;
};

class TimerEvent{
public:
    static TimerEvent* createNew(void* arg);
    static TimerEvent* createNew();

    TimerEvent(void* arg);
    ~TimerEvent();

    void setArg(void* arg) { mArg = arg; }
    void setTimeoutCallback(EventCallback cb) { mTimeoutCallback = cb; }
    bool handleEvent();

    void stop();

private:
    void* mArg;
    EventCallback mTimeoutCallback;
    bool mIsStop;
};

class IOEvent{
public:
    enum IOEventType
    {
        EVENT_NONE = 0,
        EVENT_READ = 1,
        EVENT_WRITE = 2,
        EVENT_ERROR = 4,
    };
    
    static IOEvent* createNew(int fd, void* arg);
    static IOEvent* createNew(int fd);

    IOEvent(int fd, void* arg);
    ~IOEvent();

    int getFd() const { return mFd; }
    int getEvent() const { return mEvent; }
    void setREvent(int event) { mREvent = event; }
    void setArg(void* arg) { mArg = arg; }

    void setReadCallback(EventCallback cb) { mReadCallback = cb; };
    void setWriteCallback(EventCallback cb) { mWriteCallback = cb; };
    void setErrorCallback(EventCallback cb) { mErrorCallback = cb; };

    void enableReadHandling() { mEvent |= EVENT_READ; }
    void enableWriteHandling() { mEvent |= EVENT_WRITE; }
    void enableErrorHandling() { mEvent |= EVENT_ERROR; }
    void disableReadeHandling() { mEvent &= ~EVENT_READ; }
    void disableWriteHandling() { mEvent &= ~EVENT_WRITE; }
    void disableErrorHandling() { mEvent &= ~EVENT_ERROR; }

    bool isNoneHandling() const { return mEvent == EVENT_NONE; }
    bool isReadHandling() const { return (mEvent & EVENT_READ) != 0; }
    bool isWriteHandling() const { return (mEvent & EVENT_WRITE) != 0; }
    bool isErrorHandling() const { return (mEvent & EVENT_ERROR) != 0; };

    void handleEvent();

private:
    int mFd;
    void* mArg;
    int mEvent;//希望监听的事件
    int mREvent;//本次实际检测到的事件
    EventCallback mReadCallback;//可读时调用
    EventCallback mWriteCallback;//可写时调用
    EventCallback mErrorCallback;//异常事件发生时调用
};

#endif //BXC_RTSPSERVER_EVENT_H