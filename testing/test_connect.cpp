/*
 * ***** BEGIN LICENSE BLOCK *****
 * Version: MIT
 *
 * Copyright (c) 2010-2013 Alan Antonuk
 *
 * Permission is hereby granted, free of charge, to any person
 * obtaining a copy of this software and associated documentation
 * files (the "Software"), to deal in the Software without
 * restriction, including without limitation the rights to use, copy,
 * modify, merge, publish, distribute, sublicense, and/or sell copies
 * of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS
 * BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
 * ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN
 * CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 * ***** END LICENSE BLOCK *****
 */

#ifdef _WIN32
#define NOMINMAX
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#endif

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <cstring>
#include <string>
#include <thread>

#include "SimpleAmqpClient/SimpleAmqpClient.h"
#include "connected_test.h"

using namespace AmqpClient;

TEST(connecting_test, connect_default) {
  Channel::ptr_t channel = Channel::Create(connected_test::GetBrokerHost());
}

TEST(connecting_test, connect_badhost) {
  EXPECT_THROW(Channel::ptr_t channel = Channel::Create("HostDoesntExist"),
               std::runtime_error);
}

TEST(connecting_test, open_badhost) {
  Channel::OpenOpts opts = connected_test::GetTestOpenOpts();
  opts.host = "HostDoesNotExist";
  EXPECT_THROW(Channel::ptr_t channel = Channel::Open(opts),
               std::runtime_error);
}

TEST(connecting_test, connect_badauth) {
  EXPECT_THROW(Channel::ptr_t channel = Channel::Create(
                   connected_test::GetBrokerHost(), 5672, "baduser", "badpass"),
               AccessRefusedException);
}

TEST(connecting_test, open_badauth) {
  Channel::OpenOpts opts = connected_test::GetTestOpenOpts();
  opts.auth = Channel::OpenOpts::BasicAuth("baduser", "badpass");
  EXPECT_THROW(Channel::ptr_t channel = Channel::Open(opts),
               AccessRefusedException);
}

TEST(connecting_test, connect_badframesize) {
  // AMQP Spec says we have a minimum frame size of 4096
  EXPECT_THROW(
      Channel::ptr_t channel = Channel::Create(
          connected_test::GetBrokerHost(), 5672, "guest", "guest", "/", 400),
      AmqpResponseLibraryException);
}

TEST(connecting_test, open_badframesize) {
  // AMQP Spec says we have a minimum frame size of 4096
  Channel::OpenOpts opts = connected_test::GetTestOpenOpts();
  opts.frame_max = 400;
  EXPECT_THROW(Channel::ptr_t channel = Channel::Open(opts),
               AmqpResponseLibraryException);
}

TEST(connecting_test, open_zeroframesize) {
  // 0 means "no limit" in the AMQP spec, but RabbitMQ rejects it and newer
  // rabbitmq-c clamps it to the 4096 minimum, so it is treated as invalid.
  Channel::OpenOpts opts = connected_test::GetTestOpenOpts();
  opts.frame_max = 0;
  EXPECT_THROW(Channel::ptr_t channel = Channel::Open(opts),
               AmqpResponseLibraryException);
}

TEST(connecting_test, open_minframesize) {
  Channel::OpenOpts opts = connected_test::GetTestOpenOpts();
  opts.frame_max = 4096;
  Channel::ptr_t channel = Channel::Open(opts);
}

TEST(connecting_test, connect_badvhost) {
  EXPECT_THROW(Channel::ptr_t channel =
                   Channel::Create(connected_test::GetBrokerHost(), 5672,
                                   "guest", "guest", "nonexitant_vhost"),
               NotAllowedException);
}

TEST(connecting_test, open_badvhost) {
  Channel::OpenOpts opts = connected_test::GetTestOpenOpts();
  opts.vhost = "bad_vhost";
  EXPECT_THROW(Channel::ptr_t channel = Channel::Open(opts),
               NotAllowedException);
}

TEST(connecting_test, connect_using_uri) {
  std::string host_uri = "amqp://" + connected_test::GetBrokerHost();
  Channel::ptr_t channel = Channel::CreateFromUri(host_uri);
}

TEST(connecting_test, openopts_from_uri) {
  Channel::OpenOpts expected;
  expected.host = "host";
  expected.vhost = "vhost";
  expected.port = 123;
  expected.auth = Channel::OpenOpts::BasicAuth("user", "pass");

  EXPECT_EQ(expected,
            Channel::OpenOpts::FromUri("amqp://user:pass@host:123/vhost"));
}

TEST(connecting_test, openopts_from_uri_defaults) {
  Channel::OpenOpts expected;
  expected.host = "host";
  expected.vhost = "/";
  expected.port = 5672;
  expected.auth = Channel::OpenOpts::BasicAuth("guest", "guest");
  EXPECT_EQ(expected, Channel::OpenOpts::FromUri("amqp://host"));
}

TEST(connecting_test, openopts_from_amqps_uri) {
  Channel::OpenOpts expected;
  expected.host = "host";
  expected.vhost = "vhost";
  expected.port = 123;
  expected.auth = Channel::OpenOpts::BasicAuth("user", "pass");
  expected.tls_params = Channel::OpenOpts::TLSParams();
}

TEST(connecting_test, openopts_fromuri_bad) {
  EXPECT_THROW(Channel::OpenOpts::FromUri("not-a-valid-uri"), BadUriException);
}

namespace {

#ifdef _WIN32
typedef SOCKET socket_t;
const socket_t kInvalidSocket = INVALID_SOCKET;
inline void CloseSocket(socket_t fd) { closesocket(fd); }
inline bool IsSocketInterrupted() { return WSAGetLastError() == WSAEINTR; }
#else
typedef int socket_t;
const socket_t kInvalidSocket = -1;
inline void CloseSocket(socket_t fd) { close(fd); }
inline bool IsSocketInterrupted() { return errno == EINTR; }
#endif

inline void DisableSigpipe(socket_t fd) {
#ifdef SO_NOSIGPIPE
  int one = 1;
  setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &one, sizeof(one));
#else
  (void)fd;
#endif
}

struct SocketInitGuard {
  SocketInitGuard() {
#ifdef _WIN32
    WSADATA wsa_data;
    ok = (WSAStartup(MAKEWORD(2, 2), &wsa_data) == 0);
#else
    ok = true;
#endif
  }
  ~SocketInitGuard() {
#ifdef _WIN32
    if (ok) {
      WSACleanup();
    }
#endif
  }
  bool ok;
};

int SendAll(socket_t fd, const char *buf, int len) {
  int flags = 0;
#ifdef MSG_NOSIGNAL
  flags |= MSG_NOSIGNAL;
#endif
  int sent_total = 0;
  while (sent_total < len) {
    int n = send(fd, buf + sent_total, len - sent_total, flags);
    if (n < 0) {
      if (IsSocketInterrupted()) {
        continue;
      }
      return -1;
    }
    if (n == 0) {
      return -1;
    }
    sent_total += n;
  }
  return sent_total;
}

socket_t ConnectUpstream(const std::string &host, int port) {
  addrinfo hints;
  std::memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_UNSPEC;
  hints.ai_socktype = SOCK_STREAM;

  const std::string port_str = std::to_string(port);
  addrinfo *result = NULL;
  if (getaddrinfo(host.c_str(), port_str.c_str(), &hints, &result) != 0) {
    return kInvalidSocket;
  }

  socket_t fd = kInvalidSocket;
  for (addrinfo *rp = result; rp != NULL; rp = rp->ai_next) {
    fd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
    if (fd == kInvalidSocket) {
      continue;
    }
    if (connect(fd, rp->ai_addr, static_cast<int>(rp->ai_addrlen)) == 0) {
      DisableSigpipe(fd);
      break;
    }
    CloseSocket(fd);
    fd = kInvalidSocket;
  }
  freeaddrinfo(result);
  return fd;
}

class LoopbackProxy {
 public:
  LoopbackProxy(const std::string &target_host, int target_port)
      : target_host_(target_host),
        target_port_(target_port),
        listen_fd_(kInvalidSocket),
        port_(0),
        paused_(false),
        stop_(false) {
    if (!wsa_guard_.ok) {
      return;
    }

    listen_fd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd_ == kInvalidSocket) {
      return;
    }

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = 0;

    if (bind(listen_fd_, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) !=
            0 ||
        listen(listen_fd_, 1) != 0) {
      CloseSocket(listen_fd_);
      listen_fd_ = kInvalidSocket;
      return;
    }

    sockaddr_in bound;
    std::memset(&bound, 0, sizeof(bound));
#ifdef _WIN32
    int bound_len = sizeof(bound);
#else
    socklen_t bound_len = sizeof(bound);
#endif
    if (getsockname(listen_fd_, reinterpret_cast<sockaddr *>(&bound),
                    &bound_len) != 0) {
      CloseSocket(listen_fd_);
      listen_fd_ = kInvalidSocket;
      return;
    }
    port_ = ntohs(bound.sin_port);
    worker_ = std::thread(&LoopbackProxy::Run, this);
  }

  ~LoopbackProxy() { Stop(); }

  int port() const { return port_; }

  void Pause() { paused_.store(true); }

  void Stop() {
    stop_.store(true);
    if (worker_.joinable()) {
      worker_.join();
    }
    if (listen_fd_ != kInvalidSocket) {
      CloseSocket(listen_fd_);
      listen_fd_ = kInvalidSocket;
    }
  }

 private:
  static bool ForwardOnce(socket_t from, socket_t to) {
    char buf[4096];
    int n = recv(from, buf, static_cast<int>(sizeof(buf)), 0);
    if (n < 0) {
      return IsSocketInterrupted();
    }
    if (n == 0) {
      return false;
    }
    return SendAll(to, buf, n) == n;
  }

  static int WaitReadable(socket_t fd1, socket_t fd2, fd_set *readfds) {
#ifndef _WIN32
    if (fd1 < 0 || fd1 >= FD_SETSIZE ||
        (fd2 != kInvalidSocket && (fd2 < 0 || fd2 >= FD_SETSIZE))) {
      errno = EINVAL;
      return -1;
    }
#endif
    FD_ZERO(readfds);
    FD_SET(fd1, readfds);
    int nfds = 0;
#ifndef _WIN32
    nfds = fd1 + 1;
#endif
    if (fd2 != kInvalidSocket) {
      FD_SET(fd2, readfds);
#ifndef _WIN32
      if (fd2 + 1 > nfds) {
        nfds = fd2 + 1;
      }
#endif
    }
    timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = 50000;
    return select(nfds, readfds, NULL, NULL, &tv);
  }

  void Run() {
    socket_t client_fd = kInvalidSocket;
    while (!stop_.load()) {
      fd_set readfds;
      int ready = WaitReadable(listen_fd_, kInvalidSocket, &readfds);
      if (ready < 0) {
        if (IsSocketInterrupted()) {
          continue;
        }
        return;
      }
      if (ready == 0) {
        continue;
      }
      client_fd = accept(listen_fd_, NULL, NULL);
      if (client_fd == kInvalidSocket) {
        if (IsSocketInterrupted()) {
          continue;
        }
        return;
      }
      break;
    }

    if (client_fd == kInvalidSocket) {
      return;
    }
    DisableSigpipe(client_fd);

    socket_t upstream_fd = ConnectUpstream(target_host_, target_port_);
    if (upstream_fd == kInvalidSocket) {
      CloseSocket(client_fd);
      return;
    }

    while (!stop_.load()) {
      if (paused_.load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(20));
        continue;
      }

      fd_set readfds;
      int ready = WaitReadable(client_fd, upstream_fd, &readfds);
      if (ready < 0) {
        if (IsSocketInterrupted()) {
          continue;
        }
        break;
      }
      if (ready == 0) {
        continue;
      }
      if (paused_.load()) {
        continue;
      }

      if (FD_ISSET(client_fd, &readfds) &&
          !ForwardOnce(client_fd, upstream_fd)) {
        break;
      }
      if (FD_ISSET(upstream_fd, &readfds) &&
          !ForwardOnce(upstream_fd, client_fd)) {
        break;
      }
    }

    CloseSocket(upstream_fd);
    CloseSocket(client_fd);
  }

  SocketInitGuard wsa_guard_;
  std::string target_host_;
  int target_port_;
  socket_t listen_fd_;
  int port_;
  std::atomic<bool> paused_;
  std::atomic<bool> stop_;
  std::thread worker_;
};

}  // namespace

TEST(connecting_test, openopts_heartbeat_default_and_equality) {
  Channel::OpenOpts opts1;
  Channel::OpenOpts opts2;
  EXPECT_EQ(Channel::OpenOpts::HEARTBEAT_DISABLED, opts1.heartbeat_sec);
  EXPECT_EQ(0, opts1.heartbeat_sec);
  EXPECT_EQ(opts1, opts2);

  opts2.heartbeat_sec = 10;
  EXPECT_FALSE(opts1 == opts2);

  opts1.heartbeat_sec = 10;
  EXPECT_EQ(opts1, opts2);

  EXPECT_EQ(Channel::OpenOpts::HEARTBEAT_DISABLED,
            Channel::OpenOpts::FromUri("amqp://host").heartbeat_sec);
}

TEST(connecting_test, open_negative_heartbeat) {
  Channel::OpenOpts opts = connected_test::GetTestOpenOpts();
  opts.host = "HostDoesNotExist";
  opts.heartbeat_sec = -1;
  EXPECT_THROW(Channel::ptr_t channel = Channel::Open(opts),
               AmqpResponseLibraryException);
}

TEST(connecting_test, open_overflow_heartbeat) {
  Channel::OpenOpts opts = connected_test::GetTestOpenOpts();
  opts.host = "HostDoesNotExist";
  opts.heartbeat_sec = 65536;
  EXPECT_THROW(Channel::ptr_t channel = Channel::Open(opts),
               AmqpResponseLibraryException);
}

TEST(connecting_test, open_valid_heartbeat) {
  Channel::OpenOpts opts = connected_test::GetTestOpenOpts();
  opts.heartbeat_sec = 10;
  Channel::ptr_t channel = Channel::Open(opts);
}

TEST(connecting_test, open_max_heartbeat) {
  Channel::OpenOpts opts = connected_test::GetTestOpenOpts();
  opts.heartbeat_sec = 65535;
  Channel::ptr_t channel = Channel::Open(opts);
}

TEST(connecting_test, open_heartbeat_keeps_alive) {
  Channel::OpenOpts opts = connected_test::GetTestOpenOpts();
  opts.heartbeat_sec = 1;
  Channel::ptr_t channel = Channel::Open(opts);

  const std::string queue = channel->DeclareQueue("", false, false, true, true);
  const std::string consumer = channel->BasicConsume(queue);

  Envelope::ptr_t envelope;
  EXPECT_FALSE(channel->BasicConsumeMessage(consumer, envelope, 2500));

  channel->BasicPublish("", queue, BasicMessage::Create("still alive"));
  ASSERT_TRUE(channel->BasicConsumeMessage(consumer, envelope, 2000));
  EXPECT_EQ("still alive", envelope->Message()->Body());
}

TEST(connecting_test, open_heartbeat_timeout_throws) {
  LoopbackProxy proxy(connected_test::GetBrokerHost(), 5672);
  ASSERT_GT(proxy.port(), 0);

  Channel::OpenOpts opts = connected_test::GetTestOpenOpts();
  opts.host = "127.0.0.1";
  opts.port = proxy.port();
  opts.heartbeat_sec = 1;

  Channel::ptr_t channel = Channel::Open(opts);
  const std::string queue = channel->DeclareQueue("", false, false, true, true);
  const std::string consumer = channel->BasicConsume(queue);

  proxy.Pause();

  Envelope::ptr_t envelope;
  bool caught = false;
  try {
    channel->BasicConsumeMessage(consumer, envelope, 10000);
  } catch (const AmqpLibraryException &e) {
    caught = true;
    EXPECT_NE(static_cast<const HeartbeatTimeoutException *>(NULL),
              dynamic_cast<const HeartbeatTimeoutException *>(&e));
    EXPECT_LT(e.ErrorCode(), 0);
    EXPECT_NE(std::string::npos, std::string(e.what()).find("heartbeat"));
  }
  ASSERT_TRUE(caught);

  EXPECT_THROW(channel->BasicConsumeMessage(consumer, envelope, 100),
               ConnectionClosedException);
  EXPECT_THROW(channel->CheckExchangeExists("amq.direct"),
               ConnectionClosedException);
  EXPECT_THROW(channel->CheckQueueExists(queue), ConnectionClosedException);
  channel.reset();
}
