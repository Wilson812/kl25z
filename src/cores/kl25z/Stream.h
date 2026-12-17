/*
 * Stream.h - Arduino Stream class for the local KL25Z core
 */
#ifndef Stream_h
#define Stream_h

#include <stdint.h>
#include "Print.h"

enum LookaheadMode { SKIP_ALL, SKIP_NONE, SKIP_WHITESPACE };

#define NO_IGNORE_CHAR '\x01'

class Stream : public Print {
  protected:
    unsigned long _timeout;
    unsigned long _startMillis;
    int timedRead();
    int timedPeek();
    int peekNextDigit(LookaheadMode lookahead, bool detectDecimal);

  public:
    Stream() : _timeout(1000), _startMillis(0) {}
    virtual int available() = 0;
    virtual int read() = 0;
    virtual int peek() = 0;

    void setTimeout(unsigned long timeout) { _timeout = timeout; }
    unsigned long getTimeout(void) { return _timeout; }

    bool find(const char *target);
    bool find(uint8_t *target) { return find((char *)target); }
    bool find(char *target, size_t length);
    bool findUntil(const char *target, const char *terminator);

    long parseInt(LookaheadMode lookahead = SKIP_ALL, char ignore = NO_IGNORE_CHAR);
    float parseFloat(LookaheadMode lookahead = SKIP_ALL, char ignore = NO_IGNORE_CHAR);

    size_t readBytes(char *buffer, size_t length);
    size_t readBytes(uint8_t *buffer, size_t length) { return readBytes((char *)buffer, length); }
    size_t readBytesUntil(char terminator, char *buffer, size_t length);
    size_t readBytesUntil(char terminator, uint8_t *buffer, size_t length) {
        return readBytesUntil(terminator, (char *)buffer, length);
    }

    virtual void flush() {}

    operator bool() { return true; }
};

#endif
