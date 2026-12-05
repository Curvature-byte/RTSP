#include <stdio.h>

#include "Event.h"
#include "../Base/Log.h"

TriggerEvent* TriggerEvent::createNew(void* arg){
    return new TriggerEvent(arg);
}

TriggerEvent* TriggerEvent::createNew(){
    return new TriggerEvent(NULL);
}

TriggerEvent::TriggerEvent(void* arg) : mArg(arg), mTriggerCallback(NULL){
    LOGI("TriggerEvent()");
}
TriggerEvent::~TriggerEvent() {
    LOGI("~TriggerEvent()");

}

void TriggerEvent::handleEvent(){
    if(mTriggerCallback)
        mTriggerCallback(mArg);
}

TimerEvent* TimerEvent::createNew(void* arg){
    return new TimerEvent(arg);
}

TimerEvent* TimerEvent::createNew(){
    return new TimerEvent(NULL);
}

TimerEvent::TimerEvent(void* arg) : mArg(arg), 
mTimeoutCallback(NULL),
mIsStop(false){
    LOGI("TimerEvent()");
}
TimerEvent::~TimerEvent() {
    LOGI("~TimerEvent()");
}

bool TimerEvent::handleEvent()
{
    if (mIsStop) {
        return mIsStop;
    }

    if(mTimeoutCallback)
        mTimeoutCallback(mArg);

    return mIsStop;//为什么回调执行完，还要再返回一次 `mIsStop`？因为**回调内部可能决定停止这个事件**，外层定时器管理器就可以根据返回值处理后续调度
}
void TimerEvent::stop() {
    mIsStop = true;//只是设置标志，不会立即从调度器中删除对象，也不会打断一个正在执行的回调。这些生命周期问题要和定时器管理器一起看
}
IOEvent* IOEvent::createNew(int fd, void* arg){
    if(fd < 0)
        return NULL;

    return new IOEvent(fd, arg);
}

IOEvent* IOEvent::createNew(int fd){
    if(fd < 0)
        return NULL;
   
    return new IOEvent(fd, NULL);
}

IOEvent::IOEvent(int fd, void* arg) :
    mFd(fd),
    mArg(arg),
    mEvent(EVENT_NONE),
    mREvent(EVENT_NONE),
    mReadCallback(NULL),
    mWriteCallback(NULL),
    mErrorCallback(NULL){

    LOGI("IOEvent() fd=%d",mFd);
}
IOEvent::~IOEvent() {
    LOGI("~IOEvent() fd=%d", mFd);
}

void IOEvent::handleEvent()
{
    if (mReadCallback && (mREvent & EVENT_READ))
    {
        mReadCallback(mArg);
    }

    if (mWriteCallback && (mREvent & EVENT_WRITE))
    {
        mWriteCallback(mArg);
    }
    
    if (mErrorCallback && (mREvent & EVENT_ERROR))
    {
        mErrorCallback(mArg);
    }
};
//**第一，它检查的是 `mREvent`**；**第二，这里是三个独立的 `if`。**；**第三，这个函数没有调用 `recv()` 或 `send()`**