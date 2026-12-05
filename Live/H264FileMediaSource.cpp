#include "H264FileMediaSource.h"
#include "../Base/Log.h"
#include <fcntl.h>

static inline int startCode3(uint8_t* buf);
static inline int startCode4(uint8_t* buf);

H264FileMediaSource* H264FileMediaSource::createNew(UsageEnvironment* env, const std::string& file)
{
    return new H264FileMediaSource(env, file);
    //    return New<H264FileMediaSource>::allocate(env, file);
}

H264FileMediaSource::H264FileMediaSource(UsageEnvironment* env, const std::string& file) :
    MediaSource(env) {
    mSourceName = file;
    mFile = fopen(file.c_str(), "rb");
    setFps(25);

    for (int i = 0; i < DEFAULT_FRAME_NUM; ++i) {
        mEnv->threadPool()->addTask(mTask);// 提交四项读取任务
    }
}

H264FileMediaSource::~H264FileMediaSource()
{
    fclose(mFile);
}

void H264FileMediaSource::handleTask()
{
    std::lock_guard <std::mutex> lck(mMtx);//先锁住媒体源，取得一块空闲缓冲区。

    if (mFrameInputQueue.empty())
        return;

    MediaFrame* frame = mFrameInputQueue.front();
    int startCodeNum = 0;

    while (true)
    {
        frame->mSize = getFrameFromH264File(frame->temp, FRAME_MAX_SIZE);
        if (frame->mSize < 0) {
            return;
        }
        if (startCode3(frame->temp)){
            startCodeNum = 3;
        }else{
            startCodeNum = 4;
        }
        frame->mBuf = frame->temp + startCodeNum;
        frame->mSize -= startCodeNum;

        uint8_t naluType = frame->mBuf[0] & 0x1F;
        //LOGI("startCodeNum=%d,naluType=%d,naluSize=%d", startCodeNum, naluType, frame->mSize);

        if (0x09 == naluType) {
            // discard the type byte这里 continue 丢弃的是整个 AUD NALU，不只是一个类型字节。下一次读取会继续使用同一块缓冲区，覆盖原内容
            continue;//AUD，类型 9。丢弃本次内容，继续读下一个 NALU
        }
        else if (0x07 == naluType || 0x08 == naluType) {
            //continue;
            break;//保留，退出循环
        }
        else {
            break;//保留，退出循环
        }
    }

    mFrameInputQueue.pop();
    mFrameOutputQueue.push(frame);
}

static inline int startCode3(uint8_t* buf)
{
    if (buf[0] == 0 && buf[1] == 0 && buf[2] == 1)
        return 1;
    else
        return 0;
}

static inline int startCode4(uint8_t* buf)
{
    if (buf[0] == 0 && buf[1] == 0 && buf[2] == 0 && buf[3] == 1)
        return 1;
    else
        return 0;
}

static uint8_t* findNextStartCode(uint8_t* buf, int len)
{
    int i;

    if (len < 3)
        return NULL;

    for (i = 0; i < len - 3; ++i)
    {
        if (startCode3(buf) || startCode4(buf))
            return buf;

        ++buf;
    }

    if (startCode3(buf))//最后单独判断一次三字节起始码，是因为剩余数据可能只有 3 字节，已经不适合再检查 4 字节，这也解释了为啥len - 3
        return buf;

    return NULL;
}

int H264FileMediaSource::getFrameFromH264File(uint8_t* frame, int size)// 从文件中确定一段 NALU 数据的范围大小，每一次不是恰好读取一个 NALU，而是尽量多读一些，直到遇到下一个起始码为止。返回值是本次读取的有效数据长度，并且不会缓存下一个NALU，每次读完一个完整的NALU后，文件位置会回退到下一个NALU的起始码处，下一次读取会覆盖掉本次读取的内容。
{
    if (!mFile) {
        return -1;
    }

    int r, frameSize;
    uint8_t* nextStartCode;

    r = fread(frame, 1, size, mFile);//fread() 可能读进多个 NALU。 它并不是每次恰好读一个
    if (!startCode3(frame) && !startCode4(frame)) {
        fseek(mFile, 0, SEEK_SET);
        LOGE("Read %s error, no startCode3 and no startCode4",mSourceName.c_str());
        return -1;
    }


    nextStartCode = findNextStartCode(frame + 3, r - 3);//这里frame + 3是因为为缓冲区开头已经是当前 NALU 的起始码，需要跳过它，寻找下一个边界。从偏移 3 开始，可以避开当前的三字节或四字节起始码，不会再次把缓冲区开头识别为结果。
    if (!nextStartCode) {
        fseek(mFile, 0, SEEK_SET);
        frameSize = r;//作者将本次读取到的全部数据当作最后一段，并把文件位置重置到开头，用于循环播放。
        LOGE("Read %s error, no nextStartCode, r=%d", mSourceName.c_str(),r);
    }else {
        frameSize = (nextStartCode - frame);
        fseek(mFile, frameSize - r, SEEK_CUR);
    }
    return frameSize;
}