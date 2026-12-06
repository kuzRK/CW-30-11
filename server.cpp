#include <winsock2.h>
#include <windows.h>
#include <iostream>
#include <cstdlib>

const int PORT = 8080;
const int BUFFER_SIZE = 65536;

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
  check(argc == 2, "Usage: server <output_file>");

  WSADATA wsa{};
  int E = WSAStartup(MAKEWORD(2, 2), &wsa);
  check(E == 0, "WSAStartup failed");

  SOCKET ht = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  check(ht != INVALID_SOCKET, "socket failed");

  sockaddr_in sr{};
  sr.sin_family = AF_INET;
  sr.sin_port = htons(PORT);
  sr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

  E = bind(ht, (sockaddr *)&sr, sizeof(sr));
  check(E == 0, "bind failed");

  E = listen(ht, 100);
  check(E == 0, "listen failed");

  std::cout << "Waiting for client...\n";

  SOCKET cl = accept(ht, nullptr, nullptr);
  check(cl != INVALID_SOCKET, "accept failed");

  HANDLE out = CreateFileA(
      argv[1],
      GENERIC_WRITE,
      0,
      nullptr,
      CREATE_ALWAYS,
      FILE_ATTRIBUTE_NORMAL,
      nullptr);

  check(out != INVALID_HANDLE_VALUE, "CreateFile failed");

  char bf[BUFFER_SIZE];
  int n = 0;
  unsigned long long total = 0;

  while ((n = recv(cl, bf, BUFFER_SIZE, 0)) > 0)
  {
    DWORD written = 0;

    while (written < static_cast<DWORD>(n))
    {
      DWORD bytes = 0;

      BOOL result = WriteFile(
          out,
          bf + written,
          n - written,
          &bytes,
          nullptr);

      check(result && bytes > 0, "WriteFile failed");

      written += bytes;
    }

    total += written;
  }

  check(n == 0, "recv failed");

  CloseHandle(out);
  closesocket(cl);
  closesocket(ht);
  WSACleanup();

  std::cout << "Received: " << total << " bytes\n";
}
