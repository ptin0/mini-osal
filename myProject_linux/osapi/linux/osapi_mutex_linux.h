#ifndef OSAPI_MUTEX_LINUX_H
#define OSAPI_MUTEX_LINUX_H

#include <pthread.h>
#include <time.h>

namespace osapi {

class Mutex : public MutexInterface
{
public:
    Mutex() {
        pthread_mutexattr_t attr;
        pthread_mutexattr_init(&attr);
        pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_NORMAL);
        pthread_mutex_init(&mutex_, &attr);
        pthread_mutexattr_destroy(&attr);
    }
    
    virtual ~Mutex() {
        pthread_mutex_destroy(&mutex_);
    }
    
    virtual bool lock(unsigned int timeout) {
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        
        // Convert milliseconds to seconds and nanoseconds
        ts.tv_sec += timeout / 1000;
        ts.tv_nsec += (timeout % 1000) * 1000000;
        
        // Handle nanosecond overflow
        if(ts.tv_nsec >= 1000000000) {
            ts.tv_sec += 1;
            ts.tv_nsec -= 1000000000;
        }
        
        return pthread_mutex_timedlock(&mutex_, &ts) == 0;
    }
    
    virtual void unlock() {
        pthread_mutex_unlock(&mutex_);
    }

private:
    pthread_mutex_t mutex_;
};

} // namespace osapi

#endif // OSAPI_MUTEX_LINUX_H