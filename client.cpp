#include <winsock2.h>
#include <windows.h>
#include <mswsock.h>
#include <iostream>
#include <cstdlib>

const int PORT = 8080;

void check(bool condition, const char *message)
{
  if (!condition)
  {
    std::cerr << message << '\n';
    std::exit(1);
  }
}

int main(int argc, char **argv)
{
  check(argc == 2, "Usage: client <input_file>");

  WSADATA wsa{};
  int E = WSAStartup(MAKEWORD(2, 2), &wsa);
  check(E == 0, "WSAStartup failed");

  SOCKET cl = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  check(cl != INVALID_SOCKET, "socket failed");

  sockaddr_in sr{};
  sr.sin_family = AF_INET;
  sr.sin_port = htons(PORT);
  sr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

  E = connect(cl, (sockaddr *)&sr, sizeof(sr));
  check(E == 0, "connect failed");

  HANDLE in = CreateFileA(
      argv[1],
      GENERIC_READ,
      FILE_SHARE_READ,
      nullptr,
      OPEN_EXISTING,
      FILE_ATTRIBUTE_NORMAL,
      nullptr);

  check(in != INVALID_HANDLE_VALUE, "CreateFile failed");

  LARGE_INTEGER size{};
  BOOL result = GetFileSizeEx(in, &size);
  check(result, "GetFileSizeEx failed");

  check(size.QuadPart <= 2147483646LL, "File is too large");

  if (size.QuadPart > 0)
  {
    result = TransmitFile(
        cl,
        in,
        0,
        0,
        nullptr,
        nullptr,
        0);

    check(result, "TransmitFile failed");
  }

  E = shutdown(cl, SD_SEND);
  check(E == 0, "shutdown failed");

  CloseHandle(in);
  closesocket(cl);
  WSACleanup();

  std::cout << "Sent: " << size.QuadPart << " bytes\n";
}
