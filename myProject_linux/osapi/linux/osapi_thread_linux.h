#ifndef OSAPI_THREAD_LINUX_H
#define OSAPI_THREAD_LINUX_H

#include <stdlib.h>
#include <pthread.h>
#include <sched.h>
#include <signal.h>
#include <unistd.h>
#include <sys/resource.h>
#include <errno.h>

#include <stdio.h>


namespace osapi {

/** Thread interface implementation for Windows. */
class Thread : public ThreadInterface
{
    private:
        pthread_attr_t config;
        struct sched_param param;
        pthread_t handle;
        pid_t tid;
        const char* name;
        int priority {0};
        bool is_running = {false};
        Joinable joinable;

        int get_thread_state(pid_t tid) {
            char filename[256];
            sprintf(filename, "/proc/self/task/%d/status", tid);

            int fd = open(filename, O_RDONLY);
            if (fd == -1) {
                return -1; // Error
            }

            char buf[256];
            ssize_t len = read(fd, buf, sizeof(buf));
            close(fd);

            if (len == -1) {
                return -1; // Error
            }

            // Parse the state from the file
            char* state_str = strstr(buf, "State:");
            if (state_str == NULL) {
                return -1; // Error
            }

            state_str += 6; // Skip "State: "
            while (*state_str == ' ') {
                state_str++;
            }

            // Convert the state string to a numerical value
            int state;
            if (strcmp(state_str, "R (running)") == 0) {
                state = 1; // Running
            } else if (strcmp(state_str, "S (sleeping)") == 0) {
                state = 2; // Sleeping
            } else if (strcmp(state_str, "D (disk sleep)") == 0) {
                state = 3; // Disk sleep
            } else if (strcmp(state_str, "T (stopped)") == 0) {
                state = 4; // Stopped
            } else if (strcmp(state_str, "t (tracing stop)") == 0) {
                state = 5; // Tracing stop
            } else if (strcmp(state_str, "Z (zombie)") == 0) {
                state = 6; // Zombie
            } else if (strcmp(state_str, "X (dead)") == 0) {
                state = 7; // Dead
            } else {
                state = -1; // Unknown state
            }

            return state;
}

    public:

        static void* threadFunction(void* argument) {
			Thread* osapiThreadObject = reinterpret_cast<Thread*>(argument);
			if (osapiThreadObject) {
                osapiThreadObject->tid = gettid();
                osapiThreadObject->is_running = true;
				osapiThreadObject->job();
                osapiThreadObject->is_running = false;
			}
			//vTaskDelete(NULL); // this is required in FreeRTOS to make sure that the thread does not just simply return
            return 0;
		}

        /** Thread constructor.
         *  @param[in] priority thread priority
         *  @param[in] stackSize thread stack size in bytes
         *  @param[in] isJoinable decides if the thread supports join operation or not
         *  @param[in] name optional thread name
         */
        Thread(int priority, unsigned int stackSize, Joinable isJoinable, const char* name = "unnamed") {
            pthread_attr_init(&this->config);
            pthread_attr_setstacksize(&this->config, stackSize);

            this->name = name;
            this->joinable = isJoinable;
            this->priority = priority;
            if ( isJoinable == Joinable::NOT_JOINABLE ) {
                pthread_attr_setdetachstate( &this->config, PTHREAD_CREATE_DETACHED );
            }
        }
        
        /** Virtual destructor required to properly destroy derived class objects. */
        virtual ~Thread() { 
            pthread_attr_destroy(&this->config);
        }
        
        /** Runs the thread.
         *  @retval true if the thread was started successfully,
         *  @retval false if the thread was not started successfully, or the thread was already running
         */
        virtual bool run() {
			
            pthread_create(&this->handle, &this->config, threadFunction, this);
            
            if ( this->handle ) {
                while ( !this->is_running ) { ; }
                errno = ENOENT;
                if (setpriority(PRIO_PROCESS, this->tid, this->priority) != 0 ) {
                    printf("Init prio set err: %d", errno);
                    return false;
                }
                    
    
                return true;
            } else return false;

        }
        
        /** Checks if the thread is running.
         *  @retval true if the thread is running
         *  @retval false if the thread is not running
         */
        virtual bool isRunning() {
			if ( this->is_running ) return true;
        	else return false;
        }

        /** Waits for the thread to finish executing, with a given timeout.
         *  @param timeout[in] number of milliseconds to wait for the thread to finish executing
         *  @retval true if the thread was successfully joined in the given time
         *  @retval false if the thread was not joined within the given time or the thread is not joinable at all
         */
        virtual bool join(unsigned int timeout) {
			auto ret = pthread_join(this->handle, NULL);

            if ( ret == 0 ) return true;
        	else return false;
        }

        /** Checks, if the thread is joinable.
         *  @retval true if the thread is joinable
         *  @retval false if the thread is not joinable
         */
        virtual bool isJoinable() {
			if ( this->joinable ) return true;
        	else return false;
        }

        /** Suspends thread execution.
         *  @retval true if the thread was suspended successfully
         *  @retval false if the thread was not suspended for some reason
         */
        virtual bool suspend() {
            if ( !this->tid ) { return false; }
            if ( this->joinable == Joinable::NOT_JOINABLE ) { return false; }
            if ( this->getState() == ThreadState::INACTIVE ) { return false; }

			pthread_kill(this->tid, SIGSTOP);
        	return true;
        }

        /** Resumes thread execution.
         *  @retval true if the thread was resumed successfully
         *  @retval false if the thread was not resumed for some reason
         */
        virtual bool resume() {
			if ( !this->tid ) { return false; }
            if ( this->joinable == Joinable::NOT_JOINABLE ) { return false; }
            if ( this->getState() == ThreadState::INACTIVE ) { return false; }
            
			pthread_kill(this->tid, SIGCONT);
        	return true;
        }

        /** Sets thread priority
         *  @param[in] priority new thread priority
         *  @retval true if the priority for the thread was set successfully
         *  @retval false if the priority for the thread was not set successfully for some reason
         */
        virtual bool setPriority(int priority) {
            if ( !this->is_running ) { return false; }

            setpriority(PRIO_PROCESS, this->tid, priority);
            return true;
        }

        /** Gets the thread priority
         *  @return current thread priority
         */
        virtual int getPriority() {
            if ( !this->is_running ) { return -100; }

            errno = ENOENT;
            auto prio = getpriority(PRIO_PROCESS, this->tid);

            return prio;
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
            if ( !this->handle ) return ThreadState::UNKNOWN;
            if ( !this->is_running ) return ThreadState::INACTIVE;

			int state = get_thread_state(this->tid);
            switch (state) {
                case 1:
                    return ThreadState::RUNNING;
                case 2:
                    return ThreadState::UNKNOWN; //SLEEPING;
                case 3:
                    return ThreadState::UNKNOWN; //DISK_SLEEP;
                case 4:
                    return ThreadState::SUSPENDED;
                case 5:
                    return ThreadState::UNKNOWN; //TRACING_STOP;
                case 6:
                    return ThreadState::UNKNOWN; //ZOMBIE;
                case 7:
                    return ThreadState::UNKNOWN; //DEAD;
                default:
                    return UNKNOWN;
            }
        }

        /** Gets the total size of the stack assigned for this thread
         *  @return total stack size in number of bytes
         */
        virtual unsigned int getTotalStackSize() {
			size_t stackSize;
            int result = pthread_attr_getstacksize(&config, &stackSize);
            return (result == 0) ? static_cast<unsigned int>(stackSize) : 0;
        }

        /** Gets the size of the high watermark stack use for this thread
         *  @return number of bytes used on the stack
         */
        virtual unsigned int getUsedStackSize() {
            pthread_attr_t attr;
            size_t stackSize;
            void *stackAddr;
            int result = pthread_getattr_np(this->handle, &attr);
            if (result != 0) {
                return 0;
            }
            result = pthread_attr_getstack(&attr, &stackAddr, &stackSize);
            pthread_attr_destroy(&attr);
            if (result != 0) {
                return 0;
            }

            // Get the current stack frame address
            void *currentFrameAddr = __builtin_frame_address(0);

            // Calculate the current stack usage
            unsigned int stackUsage = static_cast<unsigned int>((char *)stackAddr - (char *)currentFrameAddr);

            return stackUsage;
        }

    protected:

        /** Delays thread execution for a given time.
         *  @param time[in] number of milliseconds to delay thread execution
         */
        virtual void sleep(unsigned int time) {
        	usleep(time * 1000);
        }
};


} // namespace osapi

#endif // OSAPI_THREAD_LINUX_H
