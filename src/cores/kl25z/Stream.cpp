/*
 * Stream.cpp - Arduino Stream class for the local KL25Z core
 */
#include "Arduino.h"
#include "Stream.h"

int Stream::timedRead() {
    int c;
    _startMillis = millis();
    do {
        c = read();
        if (c >= 0) return c;
    } while (millis() - _startMillis < _timeout);
    return -1;
}

int Stream::timedPeek() {
    int c;
    _startMillis = millis();
    do {
        c = peek();
        if (c >= 0) return c;
    } while (millis() - _startMillis < _timeout);
    return -1;
}

int Stream::peekNextDigit(LookaheadMode lookahead, bool detectDecimal) {
    int c;
    while (1) {
        c = timedPeek();
        if (c < 0 || c == '-' ||
            (c >= '0' && c <= '9') ||
            (detectDecimal && c == '.'))
            return c;
        switch (lookahead) {
            case SKIP_NONE:
                return -1;
            case SKIP_WHITESPACE:
                switch (c) {
                    case ' ':
                    case '\t':
                    case '\r':
                    case '\n':
                        break;
                    default:
                        return -1;
                }
                break;
            case SKIP_ALL:
                break;
        }
        read();
    }
}

bool Stream::find(const char *target) {
    size_t targetLen = strlen(target);
    if (targetLen == 0) return true;
    size_t index = 0;
    while (true) {
        int c = timedRead();
        if (c < 0) return false;
        if ((char)c == target[index]) {
            if (++index == targetLen) return true;
        } else {
            index = 0;
        }
    }
}

bool Stream::find(char *target, size_t length) { return find((const char *)target); }

bool Stream::findUntil(const char *target, const char *terminator) {
    size_t targetLen = strlen(target);
    size_t termLen = strlen(terminator);
    size_t index = 0, termIndex = 0;
    while (true) {
        int c = timedRead();
        if (c < 0) return false;
        if (termLen && (char)c == terminator[termIndex]) {
            if (++termIndex == termLen) return false;
        } else {
            termIndex = 0;
        }
        if (targetLen == 0) return true;
        if ((char)c == target[index]) {
            if (++index == targetLen) return true;
        } else {
            index = 0;
        }
    }
}

long Stream::parseInt(LookaheadMode lookahead, char ignore) {
    bool isNegative = false;
    long value = 0;
    int c;

    c = peekNextDigit(lookahead, false);
    if (c < 0) return 0;

    do {
        if (c == ignore) { c = timedRead(); continue; }
        if (c == '-') { isNegative = true; c = timedRead(); continue; }
        if (c < '0' || c > '9') break;
        value = value * 10 + (c - '0');
        c = timedRead();
    } while (c >= 0);

    return isNegative ? -value : value;
}

float Stream::parseFloat(LookaheadMode lookahead, char ignore) {
    bool isNegative = false;
    bool isFraction = false;
    long value = 0;
    int c;
    float fraction = 1.0f;

    c = peekNextDigit(lookahead, true);
    if (c < 0) return 0;

    do {
        if (c == ignore) { c = timedRead(); continue; }
        if (c == '-') { isNegative = true; c = timedRead(); continue; }
        if (c == '.') { isFraction = true; c = timedRead(); continue; }
        if (c < '0' || c > '9') break;
        if (isFraction) {
            fraction *= 0.1f;
            value += (c - '0') * fraction;
        } else {
            value = value * 10 + (c - '0');
        }
        c = timedRead();
    } while (c >= 0);

    float result = (float)value;
    return isNegative ? -result : result;
}

size_t Stream::readBytes(char *buffer, size_t length) {
    size_t count = 0;
    while (count < length) {
        int c = timedRead();
        if (c < 0) break;
        *buffer++ = (char)c;
        count++;
    }
    return count;
}

size_t Stream::readBytesUntil(char terminator, char *buffer, size_t length) {
    size_t index = 0;
    while (index < length) {
        int c = timedRead();
        if (c < 0 || c == terminator) break;
        *buffer++ = (char)c;
        index++;
    }
    return index;
}
