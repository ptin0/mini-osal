#ifndef OSAPI_THREAD_FREERTOS_H
#define OSAPI_THREAD_FREERTOS_H

#include "osapi_thread_interface.h"
#include "FreeRTOS.h"

namespace osapi {

/** Thread interface implementation for FreeRTOS. */
class Thread : public ThreadInterface
{
protected:
		TaskHandle_t handle {NULL};
		SemaphoreHandle_t join_sem_handle {NULL};
		bool is_running;
    public:
		
		static void threadFunction(void* argument) {
			Thread* osapiThreadObject = reinterpret_cast<Thread*>(argument);
			if (osapiThreadObject) {
				osapiThreadObject->job();
				if ( osapiThreadObject->isJoinable() )
					xSemaphoreGive(osapiThreadObject->join_sem_handle);
					
			}
			vTaskDelete(NULL); // this is required in FreeRTOS to make sure that the thread does not just simply return
		}

        /** Thread constructor.
         *  @param[in] priority thread priority
         *  @param[in] stackSize thread stack size in bytes
         *  @param[in] isJoinable decides if the thread supports join operation or not
         *  @param[in] name optional thread name
         */
        Thread(int priority, unsigned int stackSize, Joinable isJoinable, const char* name = "unnamed") {
            this->name = name;
						this->priority = priority;
						this->stackSize = stackSize;
						this->joinable = isJoinable;
						this->is_running = false;
			
			if ( this->joinable ) {
				this->join_sem_handle = xSemaphoreCreateBinary();
			}
        }

        /** Virtual destructor required to properly destroy derived class objects. */
        virtual ~Thread() {
			if ( this->joinable ) { vSemaphoreDelete( join_sem_handle ); }
				
		}

        /** Runs the thread.
        *  @retval true if the thread was started successfully, 
        *  @retval false if the thread was not started successfully, or the thread was already running
        */
        virtual bool run() {
					//Double start guard
					if ( this->isRunning() )
						return false;
					
					BaseType_t thread_code = xTaskCreate(
																		threadFunction,
																		this->name,
																		this->stackSize /* / ( sizeof( size_t ) / 8 )*/,
																		this,
																		this->priority,
																		&this->handle);
					if ( thread_code == pdPASS ) {
						this->is_running = true;
						return true;
					}
					else
						return false;
        }

        /** Checks if the thread is running.
        *  @retval true if the thread is running
        *  @retval false if the thread is not running
        */
        virtual bool isRunning() {
						if ( !this->handle )
								return false;
					
						auto state = eTaskGetState( this->handle );
						switch ( state ) {
							case eReady:
							case eRunning:	return true;
							default:				return false;
						}
            //return this->is_running;
        }

        /** Waits for the thread to finish executing, with a given timeout.
         *  @param timeout[in] number of milliseconds to wait for the thread to finish executing
         *  @retval true if the thread was successfully joined in the given time
         *  @retval false if the thread was not joined within the given time or the thread is not joinable at all
         */
        virtual bool join(unsigned int timeout) {
						if ( !this->join_sem_handle )
								return false;
					
						auto res =	xSemaphoreTake(this->join_sem_handle, timeout);
						if ( res == pdTRUE ) {
							this->is_running = false;
							return true;
						} else return false;
        }

        /** Checks, if the thread is joinable.
         *  @retval true if the thread is joinable
         *  @retval false if the thread is not joinable
         */
        virtual bool isJoinable() {
            if ( this->joinable )
				return true;
			else
				return false;
        }

        /** Suspends thread execution.
         *  @retval true if the thread was suspended successfully
         *  @retval false if the thread was not suspended for some reason
         */
        virtual bool suspend() {
						if ( !this->handle )
								return false;
						
            vTaskSuspend( this->handle );
            return true;
        }

        /** Resumes thread execution.
         *  @retval true if the thread was resumed successfully
         *  @retval false if the thread was not resumed for some reason
         */
        virtual bool resume() {
						if ( !this->handle )
								return false;
            
						vTaskResume( this->handle );
            return true;
        }

        /** Sets thread priority
         *  @param[in] priority new thread priority
         *  @retval true if the priority for the thread was set successfully
         *  @retval false if the priority for the thread was not set successfully for some reason
         */
        virtual bool setPriority(int priority) {
					//TODO: Assert would be preffered
						//assert( priority <= 0 && priority > 32 );
						if ( priority <= 0 && priority > 32 )
							return false;
            
						vTaskPrioritySet( this->handle, priority );
						//TODO discuss sucess evaluation method.
            return true;
        }

        /** Gets the thread priority
         *  @return current thread priority
         */
        virtual int getPriority() {
            return uxTaskPriorityGet( this->handle );
        }

        /** Gets thread name
         *  @return name of the thread
         */
        virtual const char* getName() {
            return this->name;
        }

        /** Gets the current state of the thread
         *  @return current state of the thread
         */
        virtual ThreadState getState() {
					if ( !this->handle || !this->is_running )
						return INACTIVE;
					
					auto state = eTaskGetState( this->handle );
					switch ( state ) {
						case eReady: return READY;
						case eRunning: return RUNNING;
						case eBlocked: return BLOCKED;
						case eSuspended: return SUSPENDED;
						default: return UNKNOWN;
					}
        }               

        /** Gets the total size of the stack assigned for this thread
         *  @return total stack size in number of bytes
         */
        virtual unsigned int getTotalStackSize() {
            //if ( !this->handle )
						//		return 0;
						
						return this->stackSize;
        }

        /** Gets the size of the used stack for this thread
         *  @return number of bytes used on the stack
         */
        virtual unsigned int getUsedStackSize() {
						if ( !this->handle )
								return 0;
						
						return this->stackSize
							- ( uxTaskGetStackHighWaterMark( this->handle ) ) * 1 /*( sizeof( size_t ) / 8 )*/;
        }

    protected:

        /** Delays thread execution for a given time.
         *  @param time[in] number of milliseconds to delay thread execution
         */
        virtual void sleep(unsigned int time) {
            vTaskDelay(time);
        }
};

	class MortalThread : public Thread {
		bool kill_flag = { false };
		
		public:
			virtual void begin();
			virtual void loop();
			virtual void end();
		
			static void threadFunction(void* argument) {
			MortalThread* osapiMortalThreadObject = reinterpret_cast<MortalThread*>(argument);
			if (osapiMortalThreadObject) {
				osapiMortalThreadObject->job();
				if ( osapiMortalThreadObject->isJoinable() )
					xSemaphoreGive(osapiMortalThreadObject->join_sem_handle);
					
			}
			vTaskDelete(NULL); // this is required in FreeRTOS to make sure that the thread does not just simply return
		}
		
		
		MortalThread(int priority, unsigned int stackSize, const char* name = "unnamed")
			: Thread{ priority, stackSize, Joinable::JOINABLE, name } {
				
		}
			
		~MortalThread(){
			
		}
		
		void kill() {
			this->kill_flag = true;
		}
		
		virtual void job() {
				this->begin();
				
				while( !this->kill_flag ) this->loop();
					
				this->end();
		}
		
	};
	

} // namespace osapi

#endif // OSAPI_THREAD_FREERTOS_H
