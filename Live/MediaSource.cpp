#include "MediaSource.h"
#include "../Base/Log.h"
MediaSource::MediaSource(UsageEnvironment* env) :
    mEnv(env),mFps(0)
{

    for(int i = 0; i < DEFAULT_FRAME_NUM; ++i){
        mFrameInputQueue.push(&mFrames[i]);//进入构造函数体之前，`mFrames` 中的四个 `MediaFrame` 已经构造好了
    }
    
    mTask.setTaskCallback(taskCallback, this);//这是设置任务
}

MediaSource::~MediaSource()
{
    LOGI("~MediaSource()");
}
//**：Sink 取走一份准备好的数据**：没有数据时直接返回 `NULL`，不会等待新数据产生。不过获取互斥锁本身仍可能等待。
MediaFrame* MediaSource::getFrameFromOutputQueue() {

    std::lock_guard <std::mutex> lck(mMtx);
    if(mFrameOutputQueue.empty()){
        return NULL;
    }
    MediaFrame* frame = mFrameOutputQueue.front();
    mFrameOutputQueue.pop();

    return frame;
}

void MediaSource::putFrameToInputQueue(MediaFrame *frame) {

    std::lock_guard <std::mutex> lck(mMtx);

    mFrameInputQueue.push(frame);
    
    mEnv->threadPool()->addTask(mTask);//归还一块可重用缓冲区-> 提交一项读取任务 → 后台重新填充
}


void MediaSource::taskCallback(void* arg){
    MediaSource* source = (MediaSource*)arg;
    source->handleTask();
}
