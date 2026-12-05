#ifndef BXC_RTSPSERVER_H264FILEMEDIASOURCE_H
#define BXC_RTSPSERVER_H264FILEMEDIASOURCE_H


#include <string>
#include "MediaSource.h"

class H264FileMediaSource : public MediaSource
{
public:
    static H264FileMediaSource* createNew(UsageEnvironment* env, const std::string& file);

    H264FileMediaSource(UsageEnvironment* env, const std::string& file);
    virtual ~H264FileMediaSource();

protected:
    virtual void handleTask();//组织读取、处理起始码、移动缓冲区到输出队列

private:
    int getFrameFromH264File(uint8_t* frame, int size);// 从文件中确定一段 NALU 数据的范围

private:
    FILE* mFile;// 打开的 H.264 文件
};

#endif //BXC_RTSPSERVER_H264FILEMEDIASOURCE_H