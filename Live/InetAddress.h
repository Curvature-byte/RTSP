#ifndef BXC_RTSPSERVER_INETADDRESS_H
#define BXC_RTSPSERVER_INETADDRESS_H
#include <string>
#include <stdint.h>

#ifndef WIN32
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#else
#include <WinSock2.h>
#include <WS2tcpip.h>
#endif


class Ipv4Address
{
public:
    Ipv4Address();
    Ipv4Address(std::string ip, uint16_t port);
    void setAddr(std::string ip, uint16_t port);
    std::string getIp();
    uint16_t getPort();
    struct sockaddr* getAddr();

private:
    std::string mIp;//便于业务代码读取的 IP 字符串
    uint16_t mPort;//：便于业务代码读取的端口
    struct sockaddr_in mAddr;//便于传给 socket 系统接口的 IPv4 地址结构
};

#endif //BXC_RTSPSERVER_INETADDRESS_H