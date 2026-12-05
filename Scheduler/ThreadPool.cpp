#include "ThreadPool.h"
#include "../Base/Log.h"
ThreadPool* ThreadPool::createNew(int num)
{
    return new ThreadPool(num);
}

ThreadPool::ThreadPool(int num) :
    mThreads(num),//mThreads(num);先构造 `num` 个线程包装对象，之后 `createThreads()` 才真正启动线
    mQuit(false)
{
    createThreads();
}

ThreadPool::~ThreadPool()
{
    cancelThreads();
}

void ThreadPool::addTask(ThreadPool::Task& task)
{
    std::unique_lock <std::mutex> lck(mMtx);//获得队列锁
    mTaskQueue.push(task);//复制任务到队尾
    mCon.notify_one();//通知一个等待线程 -> 离开函数，释放锁
}

void ThreadPool::loop(){

    while(!mQuit){

        std::unique_lock <std::mutex> lck(mMtx);
        if (mTaskQueue.empty()) {
            mCon.wait(lck); //当前没有任务，调用wait() 等待期间会释放 `mMtx`，这样其他线程才能进入 `addTask()`。被唤醒后，它会重新获得锁
        }
     

        if(mTaskQueue.empty())
            continue;//这个判断有必要，因为条件变量被唤醒，并不保证队列中一定有任务。这里通过第二次检查，避免对空队列调用 `front()`

        Task task = mTaskQueue.front();
        mTaskQueue.pop();
        //离开函数，释放锁
        // lck.unlock();
        task.handle();
    }

}

void ThreadPool::createThreads()
{
    std::unique_lock <std::mutex> lck(mMtx);
    for(auto & mThread : mThreads)
        mThread.start(this);//这里传给每个线程的 `this`，都是**同一个线程池对象**。最终run函数使用的是自己线程池的this指针
}

void ThreadPool::cancelThreads()
{
    std::unique_lock <std::mutex> lck(mMtx);
    mQuit = true;
    mCon.notify_all();
    for(auto & mThread : mThreads)
        mThread.join();

    mThreads.clear();
}

void ThreadPool::MThread::run(void* arg)
{
    ThreadPool* threadPool = (ThreadPool*)arg;
    threadPool->loop();
}