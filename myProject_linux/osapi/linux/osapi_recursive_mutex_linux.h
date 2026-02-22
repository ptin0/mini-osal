#ifndef OSAPI_RECURSIVE_MUTEX_LINUX_H
#define OSAPI_RECURSIVE_MUTEX_LINUX_H

#include <pthread.h>
#include <time.h>
#include <errno.h>

namespace osapi {

class RecursiveMutex : public MutexInterface
{
public:
    RecursiveMutex() {
        pthread_mutexattr_init(&attr_);
        pthread_mutexattr_settype(&attr_, PTHREAD_MUTEX_RECURSIVE);
        pthread_mutex_init(&mutex_, &attr_);
    }
    
    virtual ~RecursiveMutex() {
        pthread_mutex_destroy(&mutex_);
        pthread_mutexattr_destroy(&attr_);
    }

    virtual bool lock(unsigned int timeout) {
        if(timeout == 0) { // Immediate try
            return pthread_mutex_trylock(&mutex_) == 0;
        }
        
        // Calculate absolute timeout time
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        ts.tv_sec += timeout / 1000;
        ts.tv_nsec += (timeout % 1000) * 1000000;
        
        // Normalize nanoseconds
        if(ts.tv_nsec >= 1000000000) {
            ts.tv_sec++;
            ts.tv_nsec -= 1000000000;
        }
        
        return pthread_mutex_timedlock(&mutex_, &ts) == 0;
    }

    virtual void unlock() {
        pthread_mutex_unlock(&mutex_);
    }

private:
    pthread_mutex_t mutex_;
    pthread_mutexattr_t attr_;
};

} // namespace osapi

#endif // OSAPI_RECURSIVE_MUTEX_LINUX_H
