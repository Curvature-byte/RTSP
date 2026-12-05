#ifndef BXC_RTSPSERVER_THREAD_H
#define BXC_RTSPSERVER_THREAD_H
#include <thread>

class Thread
{
public:
    virtual ~Thread();
    
    bool start(void *arg);//启动新线程，把参数交给它
    bool detach();//分离线程，之后不再通过这个对象等待它结束
    bool join();//等待线程结束，回收资源

protected:
    Thread();

    virtual void run(void *arg) = 0;//子类实现的具体工作

private:
    static void *threadRun(void *);//新线程的入口，负责转入子类的 run()

private:
    void *mArg;// 保存 start() 收到的工作参数
    bool mIsStart;//记录是否启动过
    bool mIsDetach;//记录是否已分离
    std::thread mThreadId;//实际的 std::thread 对象
};

#endif //BXC_RTSPSERVER_THREAD_H

