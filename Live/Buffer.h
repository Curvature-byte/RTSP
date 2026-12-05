#ifndef BXC_RTSPSERVER_BUFFER_H
#define BXC_RTSPSERVER_BUFFER_H
#include <stdlib.h>
#include <algorithm>
#include <stdint.h>
#include <assert.h>

class Buffer
{
public:
	static const int initialSize;

	explicit Buffer();
	~Buffer();

	int readableBytes() const
	{
		return mWriteIndex - mReadIndex;
	}

	int writableBytes() const
	{
		return mBufferSize - mWriteIndex;
	}
	//这个实现里主要用于计算前面已经消费、可以回收利用的空间
	int prependableBytes() const
	{
		return mReadIndex;
	}
//未消费数据的起点
	char* peek()
	{
		return begin() + mReadIndex;
	}

	const char* peek() const
	{
		return begin() + mReadIndex;
	}
//在未消费区域里查找第一个 \r\n
	const char* findCRLF() const
	{
		const char* crlf = std::search(peek(), beginWrite(), kCRLF, kCRLF + 2);
		return crlf == beginWrite() ? NULL : crlf;
	}
//从指定位置开始找第一个 \r\n
	const char* findCRLF(const char* start) const
	{
		assert(peek() <= start);
		assert(start <= beginWrite());
		const char* crlf = std::search(start, beginWrite(), kCRLF, kCRLF + 2);
		return crlf == beginWrite() ? NULL : crlf;
	}
//找未消费区域中最后一个 \r\n
	const char* findLastCrlf() const
	{
		const char* crlf = std::find_end(peek(), beginWrite(), kCRLF, kCRLF + 2);
		return crlf == beginWrite() ? NULL : crlf;
	}
	void retrieveReadZero() {
		// 自定义函数（本次读取的数据不全，已读取的数据归零，重新从头读取）
		mReadIndex = 0;
	}

	void retrieve(int len)
	{
		assert(len <= readableBytes());
		if (len < readableBytes())
		{
			mReadIndex += len;
		}
		else
		{
			retrieveAll();
		}
	}

	void retrieveUntil(const char* end)
	{
		assert(peek() <= end);
		assert(end <= beginWrite());
		retrieve(end - peek());
	}

	void retrieveAll()//恢复索引
	{
		mReadIndex = 0;
		mWriteIndex = 0;
	}
//下一次追加数据的位置
	char* beginWrite()
	{
		return begin() + mWriteIndex;
	}

	const char* beginWrite() const
	{
		return begin() + mWriteIndex;
	}
//它从尾部撤销部分有效数据，与 retrieve() 从头部消费不同
	void unwrite(int len)
	{
		assert(len <= readableBytes());
		mWriteIndex -= len;
	}

	/* 确保有足够的空间 */
	void ensureWritableBytes(int len)
	{
		if (writableBytes() < len)
		{
			makeSpace(len);
		}
		assert(writableBytes() >= len);
	}

	void makeSpace(int len)
	{
		if (writableBytes() + prependableBytes() < len) //如果剩余空间不足
		{
			/* 扩大空间 */
			mBufferSize = mWriteIndex + len;
			mBuffer = (char*)realloc(mBuffer, mBufferSize);
		}
		else //剩余空间足够
		{
			/* 移动内容 */
			int readable = readableBytes();
			std::copy(begin() + mReadIndex,
				begin() + mWriteIndex,
				begin());
			mReadIndex = 0;
			mWriteIndex = mReadIndex + readable;
			assert(readable == readableBytes());
		}
	}

	void append(const char* data, int len)
	{
		ensureWritableBytes(len); //调整扩大的空间
		std::copy(data, data + len, beginWrite()); //拷贝数据

		assert(len <= writableBytes());
		mWriteIndex += len;//重新调节写位置
	}

	void append(const void* data, int len)
	{
		append((const char*)(data), len);
	}

	int read(int fd);
	int write(int fd);

private:
// 整块内存的起点
	char* begin()
	{
		return mBuffer;
	}

	const char* begin() const
	{
		return mBuffer;
	}

private:
	char* mBuffer;// 内存起始地址
	int mBufferSize;//当前分配的总容量
	int mReadIndex; // 未消费数据的起点
	int mWriteIndex;// 有效数据的终点，也是下一次追加的位置

	static const char* kCRLF;
};

#endif //BXC_RTSPSERVER_BUFFER_H