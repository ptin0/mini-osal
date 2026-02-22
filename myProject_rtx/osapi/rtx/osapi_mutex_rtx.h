#ifndef OSAPI_MUTEX_RTX_H
#define OSAPI_MUTEX_RTX_H

#include "osapi_mutex_interface.h"
#include "cmsis_os2.h"


namespace osapi {

class Mutex : public MutexInterface
{
	const osMutexAttr_t config = {
		NULL,
		0,
		NULL,
		0
	};
	osMutexId_t handle;
	bool initialized = false;
	
	void create_mutex() {
		if ( !this->initialized ) {
			this->handle = osMutexNew( &this->config );
			this->initialized = true;
		}
	}
	
public:
	Mutex() {}
		
	virtual ~Mutex() {
		osMutexDelete( this->handle );
	}
	virtual bool lock(unsigned int timeout) {
		create_mutex();
		
		if ( osOK == osMutexAcquire( this->handle, timeout ) ) {
			return true;
		} else return false;
	}
	virtual void unlock() {
		create_mutex();
		
		osMutexRelease( this->handle );
	}
};

} // namespace osapi

#endif // OSAPI_MUTEX_RTX_H
