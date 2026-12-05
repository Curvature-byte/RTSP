#ifndef BXC_RTSPSERVER_MEDIASOURCE_H
#define BXC_RTSPSERVER_MEDIASOURCE_H
#include <queue>
#include <mutex>
#include <stdint.h>
#include "../Scheduler/UsageEnvironment.h"
#include "../Scheduler/ThreadPool.h"


#define FRAME_MAX_SIZE (1024*200)//每块缓冲区容量：200 KiB
#define DEFAULT_FRAME_NUM 4//每个媒体源的缓冲区数量：4

class MediaFrame
{

public:
    MediaFrame() :
        temp(new uint8_t[FRAME_MAX_SIZE]),
        mBuf(nullptr),
        mSize(0){
        
    }
    ~MediaFrame(){
        delete []temp;
    }
    
    uint8_t* temp;// 容器， 分配的整块内存的起始地址
    uint8_t* mBuf;// 引用容器， 当前有效媒体数据的起始地址
    int mSize;//从 mBuf 开始的有效数据长度
};

class MediaSource
{

public:

    explicit MediaSource(UsageEnvironment* env);
    virtual ~MediaSource();

    MediaFrame* getFrameFromOutputQueue();//从输出队列获取帧
    void putFrameToInputQueue(MediaFrame* frame); // 把帧送入输入队列
    int getFps() const { return mFps; }
    std::string getSourceName(){ return mSourceName;}

private:
    static void taskCallback(void* arg);
protected:
    virtual void handleTask() = 0;
    void setFps(int fps) { mFps = fps; }

protected:
    UsageEnvironment* mEnv;
    MediaFrame mFrames[DEFAULT_FRAME_NUM];//是真正的对象数组。每个元素构造时分配 200 KiB，两个队列只保存这些对象的地址，不另外复制 200 KiB 数据。
    std::queue<MediaFrame*> mFrameInputQueue;//等待被填充的空闲缓冲区
    std::queue<MediaFrame*> mFrameOutputQueue;//已经填好数据、等待 Sink 使用的缓冲区


    std::mutex mMtx;
    ThreadPool::Task mTask;
    int mFps;
    std::string mSourceName;

};
#endif //BXC_RTSPSERVER_MEDIASOURCE_H