#ifndef SIMPLEAMQPCLIENT_HEARTBEATTIMEOUTEXCEPTION_H
#define SIMPLEAMQPCLIENT_HEARTBEATTIMEOUTEXCEPTION_H
/*
 * ***** BEGIN LICENSE BLOCK *****
 * Version: MIT
 *
 * Copyright (c) 2026 Alan Antonuk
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

#include <string>

#include "SimpleAmqpClient/AmqpLibraryException.h"
#include "SimpleAmqpClient/Util.h"

#ifdef _MSC_VER
#pragma warning(push)
#pragma warning(disable : 4251 4275)
#endif

/// @file SimpleAmqpClient/HeartbeatTimeoutException.h
/// Defines AmqpClient::HeartbeatTimeoutException

namespace AmqpClient {

/**
 * Heartbeat timeout exception
 *
 * Thrown when rabbitmq-c does not receive a heartbeat or other frame from the
 * broker within the negotiated heartbeat timeout interval. When this
 * exception is thrown, the connection is closed and the Channel can no longer
 * be used (subsequent operations will throw ConnectionClosedException).
 */
class SIMPLEAMQPCLIENT_EXPORT HeartbeatTimeoutException
    : public AmqpLibraryException {
 public:
  /**
   * Factory-construct a HeartbeatTimeoutException
   */
  static HeartbeatTimeoutException CreateException();

 protected:
  /** @cond INTERNAL */
  explicit HeartbeatTimeoutException(const std::string &message,
                                     int error_code);
  /** @endcond */
};

}  // namespace AmqpClient

#ifdef _MSC_VER
#pragma warning(pop)
#endif

#endif  // SIMPLEAMQPCLIENT_HEARTBEATTIMEOUTEXCEPTION_H
