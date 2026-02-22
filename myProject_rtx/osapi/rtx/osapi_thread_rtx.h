#ifndef OSAPI_THREAD_RTX_H
#define OSAPI_THREAD_RTX_H

#include "osapi_thread_interface.h"
#include "cmsis_os2.h"
#include "rtx_os.h"
#include <stdlib.h>
#include <stdio.h>

namespace osapi {

/** Thread interface implementation for FreeRTOS. */
class Thread : public ThreadInterface
{
		private:
				const char* name;
				unsigned int stack_size;
				Joinable is_joinable;
				//int priority;
				osThreadAttr_t config;
				osThreadId_t handle;
				bool was_runned {false};
				bool is_suspended {false};
    public:
				static void threadFunction(void* argument) {
					Thread* osapiThreadObject = reinterpret_cast<Thread*>(argument);
					if (osapiThreadObject) {
						osapiThreadObject->job();
					}
					
				osThreadExit();
				}
        /** Thread constructor.
         *  @param[in] priority thread priority
         *  @param[in] stackSize thread stack size in bytes
         *  @param[in] isJoinable decides if the thread supports join operation or not
         *  @param[in] name optional thread name
         */
        Thread(int priority, unsigned int stackSize, Joinable isJoinable, const char* name = "unnamed") {
						this->config = {
							name,
							0,
							NULL,
							0,
							NULL,
							stackSize,
							osPriorityNormal,
							0,
							0
						};
						
						if ( isJoinable ) { this->config.attr_bits |= osThreadJoinable; }
						this->stack_size = stackSize;
						this->is_joinable = isJoinable;
						this->config.priority = osPriority_t(priority);
        }
        
        /** Virtual destructor required to properly destroy derived class objects. */
        virtual ~Thread() { 
					  // TODO
        }
        
        /** Runs the thread.
        *  @retval true if the thread was started successfully, 
        *  @retval false if the thread was not started successfully, or the thread was already running
        */
        virtual bool run() {
					if ( this->was_runned ) return false;
					
					this->handle = osThreadNew(this->threadFunction, this, &this->config);
            
					if ( this->handle ) {
						this->was_runned = true;
						return true;
					}
					else					return false;
        }

        /** Checks if the thread is running.
        *  @retval true if the thread is running
        *  @retval false if the thread is not running
        */
        virtual bool isRunning() {
					if ( this->handle ) {
						auto ret = this->getState();
						if ( ret == ThreadState::RUNNING || ret == ThreadState::READY ) {
							return true;
						} else {
							return false;
						}
					} else { return false; }
        }
        
        /** Waits for the thread to finish executing, with a given timeout.
         *  @param timeout[in] number of milliseconds to wait for the thread to finish executing
         *  @retval true if the thread was successfully joined in the given time
         *  @retval false if the thread was not joined within the given time or the thread is not joinable at all
         */
        virtual bool join(unsigned int timeout) {
					  
						auto res = osThreadJoin( this->handle );
					
						if ( res == osOK ) { return true; }
            else return false;
        }

        /** Checks, if the thread is joinable.
         *  @retval true if the thread is joinable
         *  @retval false if the thread is not joinable
         */
        virtual bool isJoinable() {
					  if ( this->config.attr_bits == osThreadJoinable ) { return true; }
            else return false;
        }

        /** Suspends thread execution.
         *  @retval true if the thread was suspended successfully
         *  @retval false if the thread was not suspended for some reason
         */
        virtual bool suspend() {
					  auto res = osThreadSuspend( this->handle );
					
						if ( res == osOK ) { 
							this->is_suspended = true;
							return true;
						}
            else return false;
        }           

        /** Resumes thread execution.
         *  @retval true if the thread was resumed successfully
         *  @retval false if the thread was not resumed for some reason
         */
        virtual bool resume() {
					  auto res = osThreadResume( this->handle );
					
						if ( res == osOK ) {
							this->is_suspended = false;
							return true;
						}
            else return false;
        }           

        /** Sets thread priority
         *  @param[in] priority new thread priority
         *  @retval true if the priority for the thread was set successfully
         *  @retval false if the priority for the thread was not set successfully for some reason
         */
        virtual bool setPriority(int priority) {
					auto res = osThreadSetPriority( this->handle, osPriority_t(priority) );
					
					if ( res == osOK ) { return true; }
          else return false;
        }     
        //    return false;
        //}

        /** Gets the thread priority
         *  @return current thread priority
         */
        virtual int getPriority() {
					  int res = osThreadGetPriority(this->handle);
            
						return res;
        }
        
        /** Gets thread name
         *  @return name of the thread
         */
        virtual const char* getName() {
            return this->config.name;
        }

        /** Gets the current state of the thread
         *  @return current state of the thread
         */
        virtual ThreadState getState() {
					if ( !this->was_runned ) return INACTIVE;
					
						auto state = osThreadGetState(this->handle);
					
						switch (state) {
							case osThreadState_t::osThreadRunning:
								return ThreadState::RUNNING;
							case osThreadState_t::osThreadReady:
								return ThreadState::READY;
							case osThreadState_t::osThreadInactive:
							case osThreadState_t::osThreadTerminated:
								return ThreadState::INACTIVE;
							case osThreadState_t::osThreadBlocked:
								if ( this->is_suspended ) return ThreadState::SUSPENDED;
								else return ThreadState::BLOCKED;
							case osThreadState_t::osThreadError:
								return ThreadState::INACTIVE;
							case osThreadState_t::osThreadReserved:
								return ThreadState::UNKNOWN;
						}
					
            return ThreadState::INACTIVE;
        }

        /** Gets the total size of the stack assigned for this thread
         *  @return total stack size in number of bytes
         */
        virtual unsigned int getTotalStackSize() {
            return this->config.stack_size;
        }

        /** Gets the size of the used stack for this thread
         *  @return number of bytes used on the stack
         */
        virtual unsigned int getUsedStackSize() {
					  return osThreadGetStackSize( this->handle ) - osThreadGetStackSpace( this->handle );
        }

    protected:
        /** Delays thread execution for a given time.
         *  @param time[in] number of milliseconds to delay thread execution
         */
        virtual void sleep(unsigned int time) {
					  osDelay(time);
        }

};

} // namespace osapi

#endif // OSAPI_THREAD_RTX_H
