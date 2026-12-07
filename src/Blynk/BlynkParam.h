/**
 * @file       BlynkParam.h
 * @author     Volodymyr Shymanskyy
 * @license    This project is released under the MIT License (MIT)
 * @copyright  Copyright (c) 2015 Volodymyr Shymanskyy
 * @date       Jan 2015
 * @brief      Container for handler parameters
 *
 */

#ifndef BlynkParam_h
#define BlynkParam_h

#include <string.h>
#include <stdlib.h>
#include <Blynk/BlynkConfig.h>
#include <Blynk/BlynkHelpers.h>

#define BLYNK_PARAM_KV(k, v) k "\0" v "\0"
#define BLYNK_PARAM_PLACEHOLDER_64 "PlaceholderPlaceholderPlaceholderPlaceholderPlaceholderPlaceholder"

#if !defined(BLYNK_NO_FLOAT)
extern char*        dtostrf_internal(double number, signed char width, unsigned char prec, char *s);
#endif

#if !defined(BLYNK_NO_LONGLONG)
extern long long    atoll_internal(const char *s);
extern char*        lltoa_internal(long long val, char* buf, unsigned buf_len, int base);
extern char*        ulltoa_internal(unsigned long long val, char* buf, unsigned buf_len, int base);
#endif

class BlynkParam
{
public:
    class iterator
    {
    public:
        iterator(const char* c, const char* l) : ptr(c), limit(l) {}
        static iterator invalid() { return iterator(NULL, NULL); }

        operator const char* () const   { return asStr(); }
        operator int () const           { return asInt(); }
        // An invalid iterator (e.g. a missing param[N], or a key without a value) reads as ""
        const char* asStr() const       { return isValid() ? ptr : ""; }
        const char* asString() const    { return asStr(); }
        int         asInt() const       { if(!isValid()) return 0; return atoi(ptr); }
        long        asLong() const      { if(!isValid()) return 0; return atol(ptr); }
#if !defined(BLYNK_NO_LONGLONG) && defined(BLYNK_USE_INTERNAL_ATOLL)
        long long   asLongLong() const  { if(!isValid()) return 0; return atoll_internal(ptr); }
#elif !defined(BLYNK_NO_LONGLONG)
        long long   asLongLong() const  { if(!isValid()) return 0; return atoll(ptr); }
#endif
#if !defined(BLYNK_NO_FLOAT)
        double      asDouble() const    { if(!isValid()) return 0; return atof(ptr); }
        float       asFloat() const     { if(!isValid()) return 0; return atof(ptr); }
#endif
        bool isValid() const            { return ptr != NULL && ptr < limit; }
        bool isEmpty() const            { if(!isValid()) return true; return *ptr == '\0'; }

        bool operator <  (const iterator& it) const { return ptr < it.ptr; }
        bool operator >= (const iterator& it) const { return ptr >= it.ptr; }

        iterator& operator ++() {
            if(isValid()) {
                ptr += strlen(ptr) + 1;
            }
            return *this;
        }
    private:
        const char* ptr;
        const char* limit;
    };

public:
    explicit
    BlynkParam(const void* addr, size_t length)
        : buff((char*)addr), len(length), buff_size(length)
    {}

    explicit
    BlynkParam(void* addr, size_t length, size_t buffsize)
        : buff((char*)addr), len(length), buff_size(buffsize)
    {}

    const char* asStr() const       { return len ? buff : ""; }
    const char* asString() const    { return asStr(); }
    int         asInt() const       { if(!len) return 0; return atoi(buff); }
    long        asLong() const      { if(!len) return 0; return atol(buff); }
#if !defined(BLYNK_NO_LONGLONG) && defined(BLYNK_USE_INTERNAL_ATOLL)
    long long   asLongLong() const  { if(!len) return 0; return atoll_internal(buff); }
#elif !defined(BLYNK_NO_LONGLONG)
    long long   asLongLong() const  { if(!len) return 0; return atoll(buff); }
#endif
#if !defined(BLYNK_NO_FLOAT)
    double      asDouble() const    { if(!len) return 0; return atof(buff); }
    float       asFloat() const     { if(!len) return 0; return atof(buff); }
#endif
    bool isEmpty() const            { return !len || *buff == '\0'; }

    iterator begin() const { return iterator(buff, buff+len); }
    iterator end() const   { return iterator(buff+len, buff+len); }

    iterator operator[](int index) const;
    iterator operator[](const char* key) const;

    void*  getBuffer() const { return (void*)buff; }
    size_t getLength() const { return len; }
    size_t getBuffSize() const { return buff_size; }

    // Modification
    void clear() { len = 0; }

    void add(int value);
    void add(unsigned int value);
    void add(long value);
    void add(unsigned long value);
    void add(long long value);
    void add(unsigned long long value);
#ifndef BLYNK_NO_FLOAT
    void add(float value);
    void add(double value);
#endif
    void add(const char* str);
#if defined(ARDUINO) || defined(SPARK) || defined(PARTICLE)
    void add(const String& str);
#if defined(BLYNK_HAS_PROGMEM)
    void add(const __FlashStringHelper* str);
#endif
#endif

    template<typename T, typename... Args>
    void add_multi(T last) {
        add(last);
    }

    template<typename T, typename... Args>
    void add_multi(T head, Args... tail) {
        add(head);
        add_multi(tail...);
    }

    template <typename TV>
    void add_key(const char* key, const TV& val) {
        add(key);
        add(val);
    }

    void remove_key(const char* key);

    void add_raw(const void* b, size_t l);

protected:
    size_t avail() const { return (len < buff_size) ? (buff_size - len) : 0; }

    // Commit the result of snprintf(buff+len, avail(), ...)
    // Values that do not fit (including the '\0') are dropped
    void commit_printed(int n) {
        if (n >= 0 && size_t(n) < avail()) {
            len += n + 1;
        }
    }

    char*    buff;
    size_t   len;
    size_t   buff_size;
};


class BlynkParamAllocated
    : public BlynkParam
{
public:
    BlynkParamAllocated(size_t size)
        : BlynkParam(malloc(size), 0, size)
    {
        if (!buff) {
            buff_size = 0;
        }
    }
    ~BlynkParamAllocated() {
        free(buff);
    }

    // Owns the buffer: a copy would free it twice
    BlynkParamAllocated(const BlynkParamAllocated&) = delete;
    BlynkParamAllocated& operator=(const BlynkParamAllocated&) = delete;
};

inline
BlynkParam::iterator BlynkParam::operator[](int index) const
{
    const iterator e = end();
    for (iterator it = begin(); it < e; ++it) {
        if (!index--) {
            return it;
        }
    }
    return iterator::invalid();
}

inline
BlynkParam::iterator BlynkParam::operator[](const char* key) const
{
    const iterator e = end();
    for (iterator it = begin(); it < e; ++it) {
        if (!strcmp(it.asStr(), key)) {
            return ++it;
        }
        ++it;
        if (it >= e) break;
    }
    return iterator::invalid();
}

inline
void BlynkParam::remove_key(const char* key)
{
    bool found;
    do {
        found = false;
        const iterator e = end();
        for (iterator it = begin(); it < e; ++it) {
            if (!strcmp(it.asStr(), key)) {
                const char* start = it.asStr();
                ++it; ++it;
                const char* next = (it < e) ? it.asStr() : (buff + len);
                memmove((void*)start, next, (buff+len)-next);
                len -= (next-start);
                found = true;
                break;
            }
            ++it;
            if (it >= e) break;
        }
    } while (found);
}

inline
void BlynkParam::add_raw(const void* b, size_t l)
{
    // (len + l could wrap; and buff may be NULL if allocation failed)
    if (!l || l > avail())
        return;
    memcpy(buff+len, b, l);
    len += l;
}

inline
void BlynkParam::add(const char* str)
{
    if (str == NULL) {
        add_raw("", 1);
        return;
    }
    add_raw(str, strlen(str)+1);
}

#if defined(ARDUINO) || defined(SPARK) || defined(PARTICLE)
inline
void BlynkParam::add(const String& str)
{
#if defined(ARDUINO_AVR_DIGISPARK) \
    || defined(__ARDUINO_X86__) \
    || defined(__RFduino__)

    const size_t l = str.length()+1;
    char tmp[l];
    const_cast<String&>(str).toCharArray(tmp, l);
    add_raw(tmp, l);
#else
    add(str.c_str());
#endif
}

#if defined(BLYNK_HAS_PROGMEM)

inline
void BlynkParam::add(const __FlashStringHelper* ifsh)
{
    if (ifsh == NULL) {
        add_raw("", 1);
        return;
    }
    PGM_P p = reinterpret_cast<PGM_P>(ifsh);
    size_t l = strlen_P(p) + 1;
    if (l > avail())
        return;
    memcpy_P(buff+len, p, l);
    len += l;
}

#endif

#endif

#if defined(__AVR__) || defined (ARDUINO_ARCH_ARC32)

    #include <stdlib.h>

    inline
    void BlynkParam::add(int value)
    {
        char str[2 + 3 * sizeof(value)];
        itoa(value, str, 10);
        add(str);
    }

    inline
    void BlynkParam::add(unsigned int value)
    {
        char str[1 + 3 * sizeof(value)];
        utoa(value, str, 10);
        add(str);
    }

    inline
    void BlynkParam::add(long value)
    {
        char str[2 + 3 * sizeof(value)];
        ltoa(value, str, 10);
        add(str);
    }

    inline
    void BlynkParam::add(unsigned long value)
    {
        char str[1 + 3 * sizeof(value)];
        ultoa(value, str, 10);
        add(str);
    }

#if !defined(BLYNK_NO_LONGLONG)

    inline
    void BlynkParam::add(long long value)
    {
        char str[2 + 3 * sizeof(value)];
        add(lltoa_internal(value, str, sizeof(str), 10));
    }

    inline
    void BlynkParam::add(unsigned long long value)
    {
        char str[1 + 3 * sizeof(value)];
        add(ulltoa_internal(value, str, sizeof(str), 10));
    }

#endif

#ifndef BLYNK_NO_FLOAT

    // avr-libc dtostrf prints all integer digits (FLT_MAX has 39),
    // so the buffer must fit: sign + 39 digits + '.' + precision + '\0'
    #define BLYNK_AVR_DTOSTRF_BUFF(prec) (1 + 39 + 1 + (prec) + 1)

    inline
    void BlynkParam::add(float value)
    {
        char str[BLYNK_AVR_DTOSTRF_BUFF(3)];
        dtostrf(value, 5, 3, str);
        add(str);
    }

    inline
    void BlynkParam::add(double value)
    {
        char str[BLYNK_AVR_DTOSTRF_BUFF(7)];
        dtostrf(value, 5, 7, str);
        add(str);
    }
#endif

#else

    #include <stdio.h>

    inline
    void BlynkParam::add(int value)
    {
        commit_printed(snprintf(buff+len, avail(), "%i", value));
    }

    inline
    void BlynkParam::add(unsigned int value)
    {
        commit_printed(snprintf(buff+len, avail(), "%u", value));
    }

    inline
    void BlynkParam::add(long value)
    {
        commit_printed(snprintf(buff+len, avail(), "%li", value));
    }

    inline
    void BlynkParam::add(unsigned long value)
    {
        commit_printed(snprintf(buff+len, avail(), "%lu", value));
    }

    inline
    void BlynkParam::add(long long value)
    {
        commit_printed(snprintf(buff+len, avail(), "%lli", value));
    }

    inline
    void BlynkParam::add(unsigned long long value)
    {
        commit_printed(snprintf(buff+len, avail(), "%llu", value));
    }

#ifndef BLYNK_NO_FLOAT

#if defined(BLYNK_USE_INTERNAL_DTOSTRF)

    inline
    void BlynkParam::add(float value)
    {
        char str[33];
        dtostrf_internal(value, 5, 3, str);
        add(str);
    }

    inline
    void BlynkParam::add(double value)
    {
        char str[33];
        dtostrf_internal(value, 5, 7, str);
        add(str);
    }

#else

    inline
    void BlynkParam::add(float value)
    {
        commit_printed(snprintf(buff+len, avail(), "%2.3f", value));
    }

    inline
    void BlynkParam::add(double value)
    {
        commit_printed(snprintf(buff+len, avail(), "%2.7f", value));
    }

#endif

#endif

#endif


#endif
