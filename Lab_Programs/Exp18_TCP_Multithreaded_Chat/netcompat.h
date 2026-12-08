// netcompat.h - lets the same socket code build on Windows (MinGW) and Linux/macOS
#ifndef NETCOMPAT_H
#define NETCOMPAT_H
#ifdef _WIN32
  #ifndef _WIN32_WINNT
  #define _WIN32_WINNT 0x0601
  #endif
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #include <cstdio>
  #if defined(_MSC_VER) && !defined(_SSIZE_T_DEFINED)
  #define _SSIZE_T_DEFINED
  typedef int ssize_t;
  #endif
  #define close closesocket
  #define MSG_NOSIGNAL 0
  #define SHUT_RDWR SD_BOTH
  struct WinsockStarter {                       // starts Winsock before main()
      WinsockStarter() { WSADATA d; WSAStartup(MAKEWORD(2, 2), &d); }
  };
  static WinsockStarter winsockStarter;
  inline void sleepMs(int ms) { Sleep(ms); }
  inline void setRecvTimeout(int s, int ms) {   // Windows wants a DWORD in ms
      DWORD t = ms;
      setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (const char *)&t, sizeof(t));
  }
#else
  #include <arpa/inet.h>
  #include <netdb.h>
  #include <sys/socket.h>
  #include <sys/time.h>
  #include <unistd.h>
  inline void sleepMs(int ms) { usleep(ms * 1000); }
  inline void setRecvTimeout(int s, int ms) {
      timeval tv{ms / 1000, (ms % 1000) * 1000};
      setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
  }
#endif
#endif
