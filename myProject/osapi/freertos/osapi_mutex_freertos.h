#ifndef OSAPI_MUTEX_FREERTOS_H
#define OSAPI_MUTEX_FREERTOS_H

#include "osapi_mutex_interface.h"
#include "FreeRTOS.h"
//dummy change for SVN
namespace osapi {

/** Base interface for all mutexes. */
class Mutex : public MutexInterface
{
		SemaphoreHandle_t handle;
		
    public:
			
				Mutex() {
					this->handle = xSemaphoreCreateMutex();
				}

        //Virtual destructor required to properly destroy derived class objects.
        ~Mutex() { }

        /** Locks the mutex. In case the mutex is already locked, it may cause the calling thread to block,
         *  waiting for the mutex to become unlocked, for the maximum given timeout.
         *  @param[in] timeout maximum number of milliseconds allowed to block the calling thread while waiting for mutex to become unlocked
         *  @retval true if the mutex was successfully locked (calling thread owns now this lock)
         *  @retval false if the mutex was not locked within the given time
         */
        bool lock(unsigned int timeout) {
					if ( !this->handle ) return false;
					
					if ( pdTRUE == xSemaphoreTake( this->handle, timeout ) ) {
						return true;
					} else return false;
				}

        /** Unlocks the mutex */
        void unlock() {
					if ( !this->handle ) return;
					
					xSemaphoreGive( this->handle );
				}

};

} // namespace osapi

#endif // OSAPI_MUTEX_FREERTOS_H
